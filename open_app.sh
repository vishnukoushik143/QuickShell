# Opens the shell app in a new window

# WINDOWS TERMINAL WINDOW
HISTFILE="$(dirname "$0")/data/.shell_history" exec wt.exe -d . wsl.exe $(dirname "$0")/build/shell "$@"

#  GNOME_TERMINAL WINDOW
# HISTFILE="$(dirname "$0")/data/.shell_history" exec gnome-terminal -- $(dirname "$0")/build/shell "$@"