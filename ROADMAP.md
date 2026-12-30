# Roadmap

## Before the first release

- [x] Fix the defects found by the security review and the end-to-end test, then check again
- [ ] Try each service with a real account
- [x] Publish the source code
- [ ] Mark invisible characters in the diff rows of a permission request

## To do

- [x] **MCP support**: connect Model Context Protocol servers (local and remote), choose them per project, with the same permission requests as the built-in tools
- [x] **Skills support**: find skills for the user and for the project, list them, run them from the composer with `/`, and load them only in trusted projects

Not supported yet for MCP: OAuth for remote servers, resources, prompts, sampling, elicitation, and the old HTTP+SSE transport.
- [ ] Adjustable level of detail for the agent's work (full, summary, hidden)
- [ ] Context and usage-limit meter
- [ ] Git actions: commit, branch, push, pull request
- [ ] One Git worktree per thread
- [ ] Comments on diff lines, sent back to the agent
- [ ] Built-in terminal
- [ ] Files tab and attachments
- [ ] Mouse selection in the conversation
- [x] English interface
