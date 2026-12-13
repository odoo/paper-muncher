package core

import (
	"bytes"
	"context"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"strings"
	"syscall"
	"time"

	"pmt/model"
)

// Cmd is a program to run. A zero Timeout means no limit.
type Cmd struct {
	Name    string
	Args    []string
	Env     []string // "NAME=value", on top of pmt's own
	Timeout time.Duration
}

// Outcome is how a program ended.
type Outcome struct {
	Failure model.Status // Timeout or Panic, Unset when the program ended well
	Message string       // why it failed
	Stdout  []byte
	Stderr  []byte
}

// Exec runs a program and waits for it to end.
// The error is non-nil only when the program could not start.
func Exec(ctx context.Context, program Cmd) (Outcome, error) {
	if program.Timeout > 0 {
		var cancel context.CancelFunc
		ctx, cancel = context.WithTimeout(ctx, program.Timeout)
		defer cancel()
	}

	var stdout, stderr bytes.Buffer

	cmd := exec.CommandContext(ctx, program.Name, program.Args...)
	cmd.Env = append(os.Environ(), program.Env...)
	// Its own process group, to kill the processes it starts along with it.
	cmd.SysProcAttr = &syscall.SysProcAttr{Setpgid: true}
	cmd.Cancel = func() error { return syscall.Kill(-cmd.Process.Pid, syscall.SIGKILL) }
	cmd.WaitDelay = time.Second
	cmd.Stdout = &stdout
	cmd.Stderr = &stderr

	err := cmd.Run()
	if cmd.ProcessState == nil {
		return Outcome{}, err
	}
	// The processes it started and left behind.
	syscall.Kill(-cmd.Process.Pid, syscall.SIGKILL)

	outcome := Outcome{Stdout: stdout.Bytes(), Stderr: stderr.Bytes()}
	switch {
	case cmd.ProcessState.Success():
	case errors.Is(ctx.Err(), context.DeadlineExceeded):
		outcome.Failure = model.Timeout
		outcome.Message = fmt.Sprintf("timed out after %v", program.Timeout)
	default:
		outcome.Failure = model.Panic
		outcome.Message, _, _ = strings.Cut(strings.TrimSpace(stderr.String()), "\n")
		if outcome.Message == "" {
			outcome.Message = cmd.ProcessState.String()
		}
	}
	return outcome, nil
}
