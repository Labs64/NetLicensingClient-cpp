---
name: prose-rules
description: Use when writing or reviewing prose of the NetLicensing C++ client - README, header comments, commit messages, PR descriptions and GitHub release notes.
---

# Prose rules: NetLicensing C++ client

These add to the general writing standard (for example the humanizer skill); they win where they differ.

- Clear, plain and short: no fluff, no marketing, no emoji. Say what the code does and what the reader does next.
- Every claim matches the code and the live API. A comment that names an error id, a default, a role or a status
  must have been checked against a response or the spec. Never describe a feature the code does not have: the client
  does not check signatures, so no comment may say a file can be "checked offline".
- README: one example per task. Compile every code block before publishing and run the ones that can run against
  the demo account. Link only wiki pages that answer 200; check them.
- Release notes go into the GitHub release of the version, not the README. Sections: "New", "Fixed",
  "Behaviour change". Under "Behaviour change", say what callers must do.
- Commit subjects: imperative, under about 70 characters, no ticket prefix. The body says what changes for a
  caller and why.
- Header comments: one sentence for the summary; say what is thrown and when.
