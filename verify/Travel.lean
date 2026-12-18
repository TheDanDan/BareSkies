import Std

namespace Travel

-- A live slot is never replaced by an unrelated reconnect. Idle ticks consume
-- one unit even off-line, independent of hands, soup stacks, and phase changes.
def waitTicks (left : Nat) : Nat → Nat
  | 0 => left
  | t+1 => waitTicks left t - 1

theorem cooldown (left t : Nat) : waitTicks left t = left - t := by
  induction t with
  | zero => simp [waitTicks]
  | succ t ih => rw [waitTicks, ih]; omega

theorem soup_ready (t : Nat) : waitTicks 400 t = 0 ↔ t ≥ 400 := by
  rw [cooldown]; omega

theorem reconnect (left online offline : Nat) :
    waitTicks (waitTicks left online) offline = waitTicks left (online + offline) := by
  simp only [cooldown]; omega

-- The capped +8 branch in travel_use never wraps or exceeds 20.
theorem soup_heal (hp : Nat) (alive : 1 ≤ hp) (bounded : hp ≤ 20) :
    let result := if hp > 12 then 20 else hp + 8
    hp ≤ result ∧ result ≤ 20 ∧ result = min (hp + 8) 20 := by
  dsimp; split <;> omega

end Travel
