// Cancellable HTTPS on asynchronous WinHTTP: the caller waits in short slices and may close at
// any time. Synchronous WinHTTP cannot be aborted safely from outside, hence this shim.
#include <windows.h>
#include <winhttp.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    HINTERNET ses, con, req;
    HANDLE ev;
    volatile int result;   // 1 headers, 2 data, 3 end, <0 -(Win32 error)
    int pending, done, headers;
    DWORD got;
    wchar_t *head;
    char *body;
    char buf[8192];
} bh;

static void finish(bh *b, int result) {
    b->result = result;
    SetEvent(b->ev);
}

static void CALLBACK on_status(HINTERNET h, DWORD_PTR ctx, DWORD status, LPVOID info, DWORD len) {
    bh *b = (bh *)ctx;
    if (!b) return;
    switch (status) {
    case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
        if (!WinHttpReceiveResponse(h, NULL)) finish(b, -(int)GetLastError());
        break;
    case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
        finish(b, 1);
        break;
    case WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE: {
        // Read only what has arrived: a plain read would wait to fill the buffer.
        DWORD n = *(DWORD *)info;
        if (!n) finish(b, 3);
        else if (!WinHttpReadData(h, b->buf, n < sizeof b->buf ? n : sizeof b->buf, NULL))
            finish(b, -(int)GetLastError());
        break;
    }
    case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
        b->got = len;
        finish(b, len ? 2 : 3);
        break;
    case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
        finish(b, -(int)((WINHTTP_ASYNC_RESULT *)info)->dwError);
        break;
    case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:
        // Last callback of the request handle: nothing can touch the state after it.
        if (h == b->req) {
            CloseHandle(b->ev);
            free(b->head);
            free(b->body);
            free(b);
        }
        break;
    }
}

// Returns 0 on failure; the Win32 error is then in *err.
uint64_t bh_open(const wchar_t *host, uint16_t port, uint32_t secure, const wchar_t *verb,
                 const wchar_t *path, const wchar_t *headers, const uint8_t *body, size_t body_len,
                 uint32_t *err) {
    bh *b = (bh *)calloc(1, sizeof *b);
    if (!b || body_len > 0x7fffffff) { *err = ERROR_NOT_ENOUGH_MEMORY; free(b); return 0; }
    b->ev = CreateEventW(NULL, FALSE, FALSE, NULL);
    b->head = _wcsdup(headers);
    b->body = (char *)malloc(body_len + 1);
    if (!b->ev || !b->head || !b->body) { *err = ERROR_NOT_ENOUGH_MEMORY; goto fail; }
    if (body_len) memcpy(b->body, body, body_len);

    // Plain HTTP is only ever used for localhost, which must not go through a proxy.
    b->ses = WinHttpOpen(L"Tarocco/0.1",
                         secure ? WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY : WINHTTP_ACCESS_TYPE_NO_PROXY,
                         WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC);
    if (!b->ses) goto last;
    // Resolve, connect, send, receive: a reasoning model can stay silent for minutes.
    WinHttpSetTimeouts(b->ses, 15000, 15000, 60000, 300000);
    if (WinHttpSetStatusCallback(b->ses, on_status,
            WINHTTP_CALLBACK_FLAG_ALL_NOTIFICATIONS, 0) == WINHTTP_INVALID_STATUS_CALLBACK) goto last;
    b->con = WinHttpConnect(b->ses, host, port, 0);
    if (!b->con) goto last;
    b->req = WinHttpOpenRequest(b->con, verb, path, NULL, WINHTTP_NO_REFERER,
                                WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
    if (!b->req) goto last;

    // Never follow a redirect with the key; no cookies, no automatic Windows sign-in.
    DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    DWORD off = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION | WINHTTP_DISABLE_REDIRECTS;
    DWORD wait = 300000;
    if (!WinHttpSetOption(b->req, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof never)) goto last;
    if (!WinHttpSetOption(b->req, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof off)) goto last;
    WinHttpSetOption(b->req, WINHTTP_OPTION_RECEIVE_RESPONSE_TIMEOUT, &wait, sizeof wait);

    DWORD_PTR ctx = (DWORD_PTR)b;
    if (!WinHttpSetOption(b->req, WINHTTP_OPTION_CONTEXT_VALUE, &ctx, sizeof ctx)) goto last;
    b->pending = 1;
    if (!WinHttpSendRequest(b->req, b->head, (DWORD)-1L, b->body, (DWORD)body_len,
                            (DWORD)body_len, ctx)) {
        *err = GetLastError();
        // The context is set: HANDLE_CLOSING frees the state.
        HINTERNET con = b->con, ses = b->ses;
        WinHttpCloseHandle(b->req);
        WinHttpCloseHandle(con);
        WinHttpCloseHandle(ses);
        return 0;
    }
    return (uint64_t)(uintptr_t)b;
last:
    *err = GetLastError();
fail:
    if (b->req) WinHttpCloseHandle(b->req);
    if (b->con) WinHttpCloseHandle(b->con);
    if (b->ses) WinHttpCloseHandle(b->ses);
    if (b->ev) CloseHandle(b->ev);
    free(b->head);
    free(b->body);
    free(b);
    return 0;
}

// Waits up to `ms`: 0 still waiting, 1 headers received, 2 data ready, 3 end of body, <0 error.
int32_t bh_next(uint64_t h, uint32_t ms) {
    bh *b = (bh *)(uintptr_t)h;
    if (b->done) return b->done;
    if (!b->pending) {
        b->pending = 1;
        if (!WinHttpQueryDataAvailable(b->req, NULL)) {
            b->pending = 0;
            return b->done = -(int)GetLastError();
        }
    }
    if (WaitForSingleObject(b->ev, ms) != WAIT_OBJECT_0) return 0;
    b->pending = 0;
    int r = b->result;
    if (r == 3 || r < 0) b->done = r;
    return r;
}

uint64_t bh_take(uint64_t h, uint8_t *out, size_t cap) {
    bh *b = (bh *)(uintptr_t)h;
    size_t n = b->got < cap ? b->got : cap;
    memcpy(out, b->buf, n);
    b->got = 0;
    return n;
}

uint32_t bh_status(uint64_t h) {
    bh *b = (bh *)(uintptr_t)h;
    DWORD status = 0, len = sizeof status;
    WinHttpQueryHeaders(b->req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &len, WINHTTP_NO_HEADER_INDEX);
    return status;
}

// Seconds from Retry-After; 0 when absent or given as a date.
uint32_t bh_retry_after(uint64_t h) {
    bh *b = (bh *)(uintptr_t)h;
    wchar_t text[32];
    DWORD len = sizeof text;
    if (!WinHttpQueryHeaders(b->req, WINHTTP_QUERY_CUSTOM, L"Retry-After", text, &len,
                             WINHTTP_NO_HEADER_INDEX)) return 0;
    unsigned long n = wcstoul(text, NULL, 10);
    return n > 1000000 ? 1000000 : (uint32_t)n;
}

uint64_t bh_header(uint64_t h, const wchar_t *name, uint16_t *out, size_t cap) {
    bh *b = (bh *)(uintptr_t)h;
    DWORD len = (DWORD)(cap * sizeof(wchar_t));
    if (!WinHttpQueryHeaders(b->req, WINHTTP_QUERY_CUSTOM, name, out, &len, WINHTTP_NO_HEADER_INDEX))
        return 0;
    return len / sizeof(wchar_t);
}

// Numbers no two engines of this process share: the ids of permission cards.
uint64_t bh_serial(void) {
    static volatile LONG64 last;
    return (uint64_t)InterlockedIncrement64(&last);
}

void bh_close(uint64_t h) {
    bh *b = (bh *)(uintptr_t)h;
    // `b` may be freed by the callback as soon as the request handle is closed.
    HINTERNET con = b->con, ses = b->ses;
    WinHttpCloseHandle(b->req);
    WinHttpCloseHandle(con);
    WinHttpCloseHandle(ses);
}
