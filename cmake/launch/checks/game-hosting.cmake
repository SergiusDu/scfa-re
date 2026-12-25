# The Go programs that host games.
scfa_check_setup("key=")
scfa_check_job(test)
scfa_check_needs(PROGRAMS go)
scfa_check_run(cmake -E chdir tools go vet ./cmd/control-service/ ./cmd/server-host/ ./cmd/desync-diff/ ./opsig/)
scfa_check_run(cmake -E chdir tools go test -count=1 ./cmd/control-service/ ./cmd/server-host/ ./cmd/desync-diff/ ./opsig/)
scfa_check_run_on_github("the tests of the control service need a Redis server, which the workflow starts"
  cmake -E chdir tools cmake -E env CONTROL_TEST_REDIS=127.0.0.1:6379 go test -count=1 ./cmd/control-service/)
