# Optional read-only eMMC probe. Save console output to the boot SD.
logstart
mmc dev 0
mmc read 42000000 30901 1
md.b 42000000 200
mmc read 42000000 30906 1
md.b 42000000 200
mmc read 42000000 31100 1
md.b 42000000 200
mmc dev 1
logsave
