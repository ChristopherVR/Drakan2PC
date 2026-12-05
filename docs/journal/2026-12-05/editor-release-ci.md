# Editor release test failure

The editor release job reported success even though `uiskin.test.ts` failed. The game added
**Report an Issue** to the title and pause menus, and the editor's defaults still omitted both rows.
The PowerShell step ran `npm test` and `npm run build` in order, so the successful build supplied the
step's exit code after the test failed.

The editor's menu tables now include both conditional rows and the title description. The release workflow
runs tests and the build in separate steps. The release scan buffers passing test output so mock upload
errors do not create GitHub warnings. All 1,593 editor tests and nine scanner tests passed locally.

The compiler workflow also runs the scanner tests. The two retry tests now capture and check their mock
diagnostics before either workflow can interpret the text as a live scan warning.

## Release dispatch while main advances

Release after CI approved `5afa04c2`, then GitHub resolved its dispatch of the Release workflow to
`a862f72f` after `main` advanced. The dispatcher now passes the SHA it checked. The installer job skips
an automatic dispatch when GitHub resolves it to a different commit. The editor and scan jobs depend on
the installer, so a superseded dispatch skips publication.

The dispatched installer also reached release creation after `main` had changed the workflow files.
GitHub returned HTTP 403 because the Actions token cannot tag that workflow revision. Automatic builds now
check the tip of `main` again before publication. A finished release lets the coordinator evaluate a newer
tip after its commit-policy check passes. The coordinator skips completion events for the current tip to
avoid retrying the same build.
