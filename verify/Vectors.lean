import Model

-- Decimal fields keep the fixtures independent of host byte order.
def main : IO Unit := do
  IO.println s!"D {Palette.directBits} {Palette.maxState}"
  for v in ([0, 1, 127, 128, 255, 300, 16383, 16384, 2097151, 2097152,
      268435455, 268435456, 2147483647, 2147483648, 4294967295] : List UInt32) do
    let bs := VarInt.encode v
    IO.println s!"V {v} {bs.length} {String.intercalate " " (bs.map toString)}"
  for (x,y,z) in ([(0,0,0), (-1,-1,-1), (-33554432,-2048,33554431),
      (33554431,2047,-33554432), (1234,-5,-9876)] : List (Int × Int × Int)) do
    IO.println s!"P {x} {y} {z} {Position.pack x y z}"
  for b in [4,5,6,7,8,9,Palette.directBits] do
    let n := if b == 9 then 256 else 4096
    let limit := if b == 9 then 257 else if b == Palette.directBits then Palette.maxState + 1 else 2^b
    for l in [0, Packing.longs n b - 1] do
      let w := Packing.word n b (fun i => (37*i + 3) % limit) l
      IO.println s!"L {b} {l} {w}"
