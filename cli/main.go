package main

import (
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
)

const version = "0.3.1-dev"

func usage() {
	fmt.Printf("XEROS %s\nUsage:\n  xeros <file.xrs>\n  xeros run <file.xrs>\n  xeros check <file.xrs>\n  xeros --version\n  xeros --help\n", version)
}

func findCore() (string, error) {
	if core, err := exec.LookPath("xeros-core"); err == nil {
		return core, nil
	}
	exe, err := os.Executable()
	if err != nil {
		return "", err
	}
	candidate := filepath.Join(filepath.Dir(exe), "xeros-core")
	info, err := os.Stat(candidate)
	if err == nil && info.Mode().IsRegular() && info.Mode().Perm()&0111 != 0 {
		return candidate, nil
	}
	return "", fmt.Errorf("xeros-core not found; install the runtime beside xeros or in PATH")
}

func main() {
	args := os.Args[1:]
	if len(args) == 1 && (args[0] == "--version" || args[0] == "-V") {
		fmt.Printf("XEROS %s\n", version)
		return
	}
	if len(args) == 1 && (args[0] == "--help" || args[0] == "-h") {
		usage()
		return
	}
	mode, source := "run", ""
	switch len(args) {
	case 1:
		source = args[0]
	case 2:
		if args[0] != "run" && args[0] != "check" {
			usage()
			os.Exit(64)
		}
		mode, source = args[0], args[1]
	default:
		usage()
		os.Exit(64)
	}
	if filepath.Ext(source) != ".xrs" {
		fmt.Fprintln(os.Stderr, "XEROS: expected a .xrs source file")
		os.Exit(64)
	}
	info, err := os.Stat(source)
	if err != nil || !info.Mode().IsRegular() {
		fmt.Fprintln(os.Stderr, "XEROS: source file missing or not a regular file")
		os.Exit(66)
	}
	core, err := findCore()
	if err != nil {
		fmt.Fprintln(os.Stderr, "XEROS:", err)
		os.Exit(69)
	}
	cmd := exec.Command(core, mode, source)
	if mode == "run" {
		cmd = exec.Command(core, source)
	}
	cmd.Stdin, cmd.Stdout, cmd.Stderr = os.Stdin, os.Stdout, os.Stderr
	if err := cmd.Run(); err != nil {
		if exitErr, ok := err.(*exec.ExitError); ok {
			os.Exit(exitErr.ExitCode())
		}
		fmt.Fprintln(os.Stderr, "XEROS:", err)
		os.Exit(70)
	}
}
