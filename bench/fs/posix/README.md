# fs/posix: file systems under the same fio jobs

VokFS beside JuiceFS on one machine, and ext4 on the same disk to show what the disk itself gives. The suite does not mount
anything: mount each file system first, with its data on the same disk, and give a folder in each.

```sh
vok bench run fs/posix -- --vokfs /mnt/vokfs --juicefs /mnt/juicefs --ext4 /srv/plain                      # to look
vok bench record fs/posix -- --vokfs /mnt/vokfs --juicefs /mnt/juicefs --ext4 /srv/plain --raw fs.raw      # to publish
```

`record` runs 5 rounds. Each round runs all jobs in one file system after the other and starts with another one than the round
before. It needs `fio` (3.28 or newer) and about 5 GiB in each folder. It works in a folder `vok-bench` of its own, and removes
that at the end.

`--raw` keeps the whole answer of fio for each run, one line of JSON each. On a machine that is not a checkout, use `run` with
`--raw`, and then `VOK_BENCH_REPORTED=FILE vok bench record fs/posix` in the checkout.

Say in the pull request how each file system was set up: its servers, its copies, its cache and its metadata store. VokFS with
three copies does more work than a file system with one.
