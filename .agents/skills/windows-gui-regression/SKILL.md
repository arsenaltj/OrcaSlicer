---
name: windows-gui-regression
description: Maintain OrcaSlicer GUI regression cases in Feishu or the repository, select modules and priorities, and run real Windows GUI cases with HTML evidence.
---

# Windows GUI regression

Read the checkout's `tests/gui/README.md` and `tests/gui/CASE_INDEX.md`. Match work to the user's requested cases and scope. Use the repository's existing development and evidence directories.

## Write or revise a case

- Capture an approved requirement or bug, the fixture, the user actions, and the observable result of each action. Use the existing JSON schema and semantic action and assertion names. Preserve an existing case ID while its scenario remains the same.
- Update shared operation definitions only for behavior intended across their consumers. Explain meaningful expectation or coverage changes in the same review as the product change.
- Run `python tests/gui/qa.py validate` and regenerate the index with `python tests/gui/qa.py export`. Review the changed rows and case definitions together.

## Use the team's Feishu workbook

Read the setup in `tests/gui/README.md`. For a shared link, use the authorized signed-in browser to read the requested sheets and save an exact local snapshot as documented. If the browser cannot read the sheets, ask for the authorized readback or an existing snapshot. Preserve the worksheet names, header and cell text. Use `qa.py select --sheet-snapshot` to preview the selection and `qa.py run --sheet-snapshot` to execute the same snapshot and filters.

For a requested API read, use `qa.py select --feishu` with the configured workbook and read credentials, and pass the same source and filters to `qa.py run`. Omit filters for the requested full scope. Report missing fixtures and cases awaiting an automation mapping.

For worksheet changes, use the authorized shared workbook with the documented header and stable case IDs. Keep the matched operations and their expected results in the corresponding columns. Copy the actual readback into the run evidence when validating via the browser.

## Execute and report

- Use `python -B tests/gui/qa.py run <new .tmp/dev/evidence directory> --fixtures <local manifest> --build` for the automation-backed cases. Select a subset with `--case` and read the generated HTML. Use the synchronized checkout's prepared fixture manifest. Follow the desktop setup in `tests/gui/README.md` for the scheduled entry point.
- Check the final evidence and refine the finding's cause, confidence, recommendation, fix and retest fields if the record supports it.

## Supervised execution

- Select the cases, prepare the current Windows runtime with `./dev.ps1 Run -NoLaunch` when needed, and run `qa.py prepare <new evidence directory> --verify-runtime`. Confirm the actual executable, session, isolated test profile, and pinned test asset before opening the main window.
- Use the ordinary Orca controls and the actions in `run.json`. Observe every assertion. Use local test copies and retain evidence of the actual asset identity, resulting screen or artifact, and relevant logs. Use the first failing or blocked step to close the case and continue with independent cases.
- Save the observed steps to `results.json` and run `qa.py report <evidence directory>`. Report the tested build and link the generated HTML. Use confirmed, suspected, or unknown cause labels according to the captured evidence. Follow existing generation authorization and budget rules if the scope includes real generation.
