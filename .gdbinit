define watermark
  set $i = 0
  set $n = $arg0.stackSize / 4
  while $i < $n && $arg0.stackBase[$i] == 0xdeadbeef
    set $i = $i + 1
  end
  printf "%s: %u of %u bytes used, %u free\n", $arg0.name, ($n - $i) * 4, $arg0.stackSize, $i * 4
end
