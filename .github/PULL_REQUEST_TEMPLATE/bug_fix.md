---
name: Bug Fix
about: For pull requests which fix a bug or issue.
title: ""
labels:
  - triage
assignees: ''
---

## Preface

Before opening any pull requests in this repository, please ensure that you have fully read the [contribution guidelines](https://github.com/Ayydxn/AmethystEngine/blob/master/CONTRIBUTING.md).

To indicate that you read and agreed to guidelines laid out in that document, this section (Preface) should be removed prior to submission.

## AI Usage Disclosure

If AI was used in this pull request, disclose all details of it here. You should name the agents/tools and explain what they did. Otherwise, say "None".

## Target Bug

Supply a link to the issue on the issue tracker. If there isn't one, describe the bug and how to reproduce it.

## Cause and Fix

Explain the bug and how you fixed it. The length of your explanation should be relative to size of your PR.

## Testing

Explain how you tested to make sure that the bug was removed and that nothing was affected. Include the build configuration and hardware that you tested on as well. The length of your explanation should be relative to size of your PR.

## Final Checklist

- [ ] You branched from `master` with a descriptive name.
- [ ] Your changes are scoped to this specific issue and do not include any unrelated edits.
- [ ] You are now unable to reproduce the bug with your fix whereas you were able to before it.
- [ ] You built and tested in a non-Distribution configuration.
- [ ] You reviewed and fully understand your changes, especially if AI was used.
- [ ] No original Friday Night Funkin' game assets were committed.
- [ ] If you touched the renderer/RHI, closing normally reports no validation errors or resource leaks, and window resizing, minimizing, and restoring work.
