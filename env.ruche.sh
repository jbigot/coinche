   module purge \
&& module load gcc/11.2.0/gcc-4.8.5 python/3.9.10/gcc-11.2.0 \
&& cd ~/coinche/ \
&& source .venv/bin/activate

watch() {
   clear \
&& tail -n+1 -f wk/*$(squeue -u $USER -h -SS -o%i | sed "$1q;d")*/trainer.out
}
