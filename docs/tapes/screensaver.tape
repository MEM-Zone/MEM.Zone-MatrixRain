# Idle hook: the rain starts after MATRIX_IDLE_TIMEOUT seconds at the prompt
# and any key returns to the shell.
Output docs/assets/screensaver.gif
Set Shell zsh
Set FontSize 16
Set Width 960
Set Height 540
Set Padding 16
Set Framerate 24
Set TypingSpeed 60ms
Set Theme { "name": "Phosphor", "background": "#000000", "foreground": "#c8c8c8", "cursor": "#33ff66", "selection": "#1a3d1a", "black": "#000000", "red": "#cc3333", "green": "#33cc33", "yellow": "#cccc33", "blue": "#3366cc", "magenta": "#cc33cc", "cyan": "#33cccc", "white": "#c8c8c8", "brightBlack": "#555555", "brightRed": "#ff5555", "brightGreen": "#55ff55", "brightYellow": "#ffff55", "brightBlue": "#5599ff", "brightMagenta": "#ff55ff", "brightCyan": "#55ffff", "brightWhite": "#ffffff" }

Hide
Type `export PATH="$PWD:$PATH"; source shell/matrix-rain.zsh; PROMPT='%F{green}❯%f '; clear`
Enter
Show
Sleep 500ms
Type "matrix-saver on 3"
Sleep 300ms
Enter
Sleep 4s
Sleep 5s
Type " "
Sleep 1500ms
Type "matrix-saver off"
Sleep 300ms
Enter
Sleep 1500ms
