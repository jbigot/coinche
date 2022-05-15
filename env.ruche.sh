   module purge \
&& module load gcc/11.2.0/gcc-4.8.5 python/3.9.10/gcc-11.2.0 \
&& cd ~/coinche/ \
&& source .venv/bin/activate

watch() {
   clear \
&& while [[ $(squeue -h -t R -u $USER|wc -l)  -lt $1 ]]; do sleep 1; done \
&& while [ ! -e wk/*$(squeue -h -t R -u $USER -SS -o%i | sed "$1q;d")*/trainer.out ]; do sleep 1; done \
&& tail -n+1 -f wk/*$(squeue -h -t R -u $USER -SS -o%i | sed "$1q;d")*/trainer.out
}
