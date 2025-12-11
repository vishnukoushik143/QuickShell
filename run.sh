# Runs the app in the current terminal
HISTFILE="$(dirname "$0")/data/.shell_history" exec $(dirname "$0")/build/shell "$@"