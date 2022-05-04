#!/bin/bash
#SBATCH --exclusive=user
#SBATCH --time=23:59:00
#SBATCH --gres=gpu:1
#SBATCH --nodes=1
#SBATCH --cpus-per-gpu=8
#SBATCH --mem-per-gpu=200G
#SBATCH --partition=gpua100
#SBATCH --output="/gpfs/users/%u/coinche/wk/trainer-%J.slurm.out"

set -ex
set -o errexit

BASE_DIR="${HOME}/coinche"

RUN_DIR="${BASE_DIR}/wk/$(date +%Y-%m-%d_%H-%M)-${SLURM_JOB_ID}"
mkdir -p "${RUN_DIR}"
cd "${RUN_DIR}"

touch run.out
exec &> run.out

echo -e '\n\n\n\n\n\n==========\n\n\n\n\n'
date
echo -e '\n\n\n\n\n\n==========\n\n\n\n\n'
env
echo -e '\n\n\n\n\n\n==========\n\n\n\n\n'

module purge
module load gcc/11.2.0/gcc-4.8.5 python/3.9.10/gcc-11.2.0
source "${BASE_DIR}/.venv/bin/activate"

echo -e '\n\n\n\n\n\n==========\n\n\n\n\n'
git -C "${BASE_DIR}" log -n 1
git -C "${BASE_DIR}" status
echo -e '\n\n\n\n\n\n==========\n\n\n\n\n'
date
echo -e '\n\n\n\n\n\n==========\n\n\n\n\n'

export OMP_NUM_THREADS=8
export OMP_PROC_BIND=true
"${BASE_DIR}/torchplayer/trainer.py" 2>&1 | tee trainer.out

echo -e '\n\n\n\n\n\n==========\n\n\n\n\n'

date
