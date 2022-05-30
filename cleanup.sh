#/bin/bash

cd "$(dirname "$0")/wk"

for FILE in *.slurm.out
do
	ID="$(echo "$FILE" | sed 's/[a-zA-Z_-]*\([0-9]*\).slurm.out/\1/')"
	mv "${FILE}" *-"${ID}"/
done

for DIR in *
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
