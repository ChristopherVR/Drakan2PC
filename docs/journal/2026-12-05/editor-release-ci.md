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
