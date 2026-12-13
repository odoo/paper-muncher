package core

import (
	"bytes"
	"context"
	"errors"
	"os/exec"
	"time"

	"pmt/model"
)

type Cmd struct {
	Name    string
	Args    []string
	Timeout time.Duration
}

// Outcome is how a program ended.
type Outcome struct {
	ExitCode int // -1 when a signal killed the program
	TimedOut bool
	Stdout   []byte
	Stderr   []byte
	Duration time.Duration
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
	cmd.WaitDelay = time.Second
	cmd.Stdout = &stdout
	cmd.Stderr = &stderr

	start := time.Now()

	err := cmd.Run()
	if cmd.ProcessState == nil {
		return Outcome{}, err
	}

	return Outcome{
		ExitCode: cmd.ProcessState.ExitCode(),
		TimedOut: errors.Is(ctx.Err(), context.DeadlineExceeded),
		Stdout:   stdout.Bytes(),
		Stderr:   stderr.Bytes(),
		Duration: time.Since(start),
	}, nil
}

// Status maps how the program ended to a test status.
func (o Outcome) Status() model.Status {
	switch {
	case o.TimedOut:
		return model.Timeout
	case o.ExitCode == -1:
		return model.Panic
	case o.ExitCode != 0:
		return model.Fail
	default:
		return model.Pass
	}
}
