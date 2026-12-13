package core

import (
	"context"
	"testing"
	"time"

	"pmt/model"
)

func sh(script string) Cmd {
	return Cmd{Name: "sh", Args: []string{"-c", script}}
}

func TestExecStatus(t *testing.T) {
	for _, test := range []struct {
		name   string
		script string
		want   model.Status
	}{
		{"exit zero", "exit 0", model.Pass},
		{"exit non-zero", "exit 3", model.Fail},
		{"crash", "kill -SEGV $$", model.Panic},
	} {
		t.Run(test.name, func(t *testing.T) {
			out, err := Exec(context.Background(), sh(test.script))
			if err != nil {
				t.Fatalf("Exec: %v", err)
			}
			if got := out.Status(); got != test.want {
				t.Errorf("Status() = %v, want %v", got, test.want)
			}
		})
	}
}

func TestTimeout(t *testing.T) {
	cmd := sh("exec sleep 60")
	cmd.Timeout = 200 * time.Millisecond

	start := time.Now()
	out, err := Exec(context.Background(), cmd)
	if err != nil {
		t.Fatalf("Exec: %v", err)
	}
	if got := out.Status(); got != model.Timeout {
		t.Errorf("Status() = %v, want %v", got, model.Timeout)
	}
	if took := time.Since(start); took > 2*time.Second {
		t.Errorf("Exec took %v, want < 2s", took)
	}
}

func TestStdout(t *testing.T) {
	out, err := Exec(context.Background(), sh("printf hello"))
	if err != nil {
		t.Fatalf("Exec: %v", err)
	}
	if got := string(out.Stdout); got != "hello" {
		t.Errorf("Stdout = %q, want %q", got, "hello")
	}
}

func TestNotFound(t *testing.T) {
	_, err := Exec(context.Background(), Cmd{Name: "/does/not/exist"})
	if err == nil {
		t.Error("Exec of a missing program: err = nil, want an error")
	}
}
