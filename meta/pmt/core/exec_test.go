package core

import (
	"context"
	"os"
	"strings"
	"testing"
	"time"

	"pmt/model"
)

func sh(script string) Cmd {
	return Cmd{Name: "sh", Args: []string{"-c", script}}
}

func TestExitCode(t *testing.T) {
	for _, test := range []struct {
		name    string
		script  string
		want    model.Status
		message string
	}{
		{"exit zero", "exit 0", model.Unset, ""},
		{"exit non-zero", "exit 3", model.Panic, "exit status 3"},
		{"message on stderr", "printf 'panic: boom\\nstack\\n' >&2; exit 1", model.Panic, "panic: boom"},
		{"killed by a signal", "kill -KILL $$", model.Panic, "signal: killed"},
	} {
		t.Run(test.name, func(t *testing.T) {
			out, err := Exec(context.Background(), sh(test.script))
			if err != nil {
				t.Fatalf("Exec: %v", err)
			}
			if out.Failure != test.want || out.Message != test.message {
				t.Errorf("Exec = %v %q, want %v %q", out.Failure, out.Message, test.want, test.message)
			}
		})
	}
}

func TestTimeout(t *testing.T) {
	cmd := sh("sleep 60 & wait") // the sleep must die too, or Exec waits 1s more for it
	cmd.Timeout = 200 * time.Millisecond

	start := time.Now()
	out, err := Exec(context.Background(), cmd)
	if err != nil {
		t.Fatalf("Exec: %v", err)
	}
	if out.Failure != model.Timeout {
		t.Error("Failure is not Timeout")
	}
	if took := time.Since(start); took > time.Second {
		t.Errorf("Exec took %v, want < 1s", took)
	}
}

func TestKillsWhatTheProgramLeaves(t *testing.T) {
	out, err := Exec(context.Background(), sh("sleep 60 >/dev/null 2>&1 & echo $!"))
	if err != nil {
		t.Fatalf("Exec: %v", err)
	}
	pid := strings.TrimSpace(string(out.Stdout))
	for range 50 {
		stat, err := os.ReadFile("/proc/" + pid + "/stat")
		if err != nil || strings.Contains(string(stat), ") Z ") { // gone, or dead and not yet reaped
			return
		}
		time.Sleep(20 * time.Millisecond)
	}
	t.Errorf("process %s still runs after its parent ended", pid)
}

func TestNotFound(t *testing.T) {
	_, err := Exec(context.Background(), Cmd{Name: "/does/not/exist"})
	if err == nil {
		t.Error("Exec of a missing program: err = nil, want an error")
	}
}
