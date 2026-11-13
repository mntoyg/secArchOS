case $- in
    *i*) ;;
    *) return ;;
esac

export EDITOR="vim"
export VISUAL="vim"
export PAGER="less"
export PATH="$HOME/.local/bin:$HOME/bin:/usr/local/bin:$PATH"

HISTCONTROL=ignoreboth:erasedups
HISTSIZE=50000
HISTFILESIZE=50000
shopt -s histappend checkwinsize cdspell

PS1='\[\e[0;31m\][secarch]\[\e[0m\] \[\e[0;36m\]\u\[\e[0m\]@\[\e[0;32m\]\h\[\e[0m\] \[\e[1;33m\]\w\[\e[0m\] \$ '

alias ll='ls -lahF --color=auto'
alias la='ls -A'
alias ..='cd ..'
alias ...='cd ../..'
alias grep='grep --color=auto'
alias df='df -h'
alias free='free -h'
alias ports='ss -tulnp'
alias update='sudo pacman -Syu'
alias tools='secarch-install-tools --list'
alias scan-tools='secarch-toolscanner --scan'

mkcd() { mkdir -p "$1" && cd "$1"; }
