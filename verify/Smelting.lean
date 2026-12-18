/-! One furnace tick of src/smelting.inc for a single ore kind: counts of ore,
ingots and fuel, ticks of fire left and cook progress. `time` is the fuel's
burn time. This is a mathematical model, not a proof about the C code. -/
namespace Smelting

structure Furnace where
  input : Nat
  output : Nat
  fuel : Nat
  burn : Nat
  cook : Nat

def ready (f : Furnace) : Bool := 0 < f.input && f.output < 64

def lights (f : Furnace) : Bool := f.burn - 1 == 0 && ready f && 0 < f.fuel

def fire (time : Nat) (f : Furnace) : Nat := if lights f then time else f.burn - 1

def step (time : Nat) (f : Furnace) : Furnace :=
  let burn := fire time f
  let fuel := if lights f then f.fuel - 1 else f.fuel
  if !ready f then { f with fuel, burn, cook := 0 }
  else if burn = 0 then { f with fuel, burn, cook := f.cook - 2 }
  else if f.cook + 1 < 200 then { f with fuel, burn, cook := f.cook + 1 }
  else { input := f.input - 1, output := f.output + 1, fuel, burn, cook := 0 }

/-- Ore only ever turns into its ingot, one for one. -/
theorem conserved (time : Nat) (f : Furnace) :
    (step time f).input + (step time f).output = f.input + f.output := by
  simp only [step]
  split
  · rfl
  · rename_i h
    simp [ready] at h
    split
    · rfl
    · split
      · rfl
      · simp; omega

theorem capacity (time : Nat) (f : Furnace) (h : f.output ≤ 64) :
    (step time f).output ≤ 64 := by
  simp only [step]
  split
  · exact h
  · rename_i r
    simp [ready] at r
    split
    · exact h
    · split
      · exact h
      · simp; omega

theorem cook_bounded (time : Nat) (f : Furnace) (h : f.cook < 200) :
    (step time f).cook < 200 := by
  simp only [step]
  repeat' split
  all_goals simp <;> omega

/-- Fuel is only spent when something can smelt. -/
theorem fuel_spent (time : Nat) (f : Furnace) :
    (step time f).fuel = f.fuel ∨ ready f ∧ (step time f).fuel + 1 = f.fuel := by
  have key : (step time f).fuel = if lights f then f.fuel - 1 else f.fuel := by
    simp only [step]
    repeat' split
    all_goals rfl
  rw [key]
  split
  · rename_i l
    simp [lights] at l
    exact .inr ⟨l.1.2, by omega⟩
  · exact .inl rfl

def run (time : Nat) : Nat → Furnace → Furnace
  | 0, f => f
  | n+1, f => run time n (step time f)

/-- One coal smelts exactly eight ores, one log two. -/
theorem coal_eight : (run 1600 2000 ⟨10, 0, 1, 0, 0⟩).output = 8 := by native_decide
theorem log_two : (run 400 1000 ⟨10, 0, 1, 0, 0⟩).output = 2 := by native_decide

end Smelting
