import Std

-- Arithmetic model of transfer and the two-pass move_to in inventory.c.
-- Each destination has its own available room (zero for a rejected item).
namespace Inventory

def moved (src room request : Nat) := min src (min room request)

theorem transfer (src dst limit request : Nat) (ok : dst <= limit) :
    let n := moved src (limit - dst) request
    src - n + (dst + n) = src + dst /\ dst + n <= limit /\ n <= request := by
  unfold moved
  dsimp
  omega

-- All destinations are distinct from the source. Fold over transfers
-- in slot order, including partial stacks before the first empty slot.
def distribute (src : Nat) : List Nat -> Prod Nat Nat
  | [] => (src, 0)
  | space :: rest =>
    let n := moved src space src
    let r := distribute (src - n) rest
    (r.1, n + r.2)

theorem conserve (src : Nat) (room : List Nat) :
    (distribute src room).1 + (distribute src room).2 = src /\
    (distribute src room).1 = src - room.sum := by
  induction room generalizing src with
  | nil => simp [distribute]
  | cons s rest ih =>
    specialize ih (src - moved src s src)
    simp only [distribute, List.sum_cons]
    have h : moved src s src = min src s := by unfold moved; omega
    omega

-- A batch is consumed only when it fits completely.
theorem fullCraft (batch : Nat) (room : List Nat) (fits : batch <= room.sum) :
    distribute batch room = (0, batch) := by
  have h := conserve batch room
  apply Prod.ext <;> dsimp <;> omega

end Inventory
