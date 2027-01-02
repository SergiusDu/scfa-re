include_guard()
# The Go programs of tools: the linters, and the tests of each.
function(scfa_run_check_recipe)
scfa_check_setup("key=")
scfa_check_job(test)
scfa_check_needs(PROGRAMS go gofmt)
scfa_check_run(cmake -E chdir tools go vet ./...)
# Its version is that of tools/go.mod: https://staticcheck.dev/docs/checks
scfa_check_run(cmake -E chdir tools go tool staticcheck ./...)
scfa_check_run_on_github("gofmt takes each line end of a checkout on Windows for a finding"
  cmake -E chdir tools gofmt -d .) # it ends with 1 when it would change a file
scfa_check_run(cmake -E chdir tools go test -count=1 ./...)
scfa_check_run_on_github("the tests of the control service need a Redis server, which the workflow starts"
  cmake -E chdir tools cmake -E env CONTROL_TEST_REDIS=127.0.0.1:6379 go test -count=1 ./cmd/control-service/)
# A test game's own user profile, which Windows keeps in another way than the other systems.
scfa_check_job(isolate-windows)
scfa_check_needs(PROGRAMS go)
scfa_check_run(cmake -E chdir tools go vet ./isolate ./cmd/isolated-run)
scfa_check_run(cmake -E chdir tools go test -count=1 -v ./isolate ./cmd/isolated-run)
endfunction()
