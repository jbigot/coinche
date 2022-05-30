#/bin/bash

cd "$(dirname "$0")"

for DIR in wk/*
do
	if [ -e "${DIR}/keep" ]
	then continue
	fi
	less -R "${DIR}"/t*.out
	N=RETRY
	while true
	do
		read -p "Destroy \`${DIR}'? [Nky] " ANSWER
		case "${ANSWER}" in
		[Yy])
			rm -r "${DIR}"
			break
		;;
		[Kk])
			read -p "Enter reason for keeping: " REASON
			echo "${REASON}" > "${DIR}/keep"
			break
		;;
		[Nn])
			break
		;;
		"")
			break
		;;
		*)
			echo "Please answer one of:"
			echo " * y: remove directory"
			echo " * n: do not remove directory"
			echo " * k: keep without asking in next cleanups"
		;;
		esac
	done
done
