import Std

namespace VarInt

-- Nat bytes, bounded below. Fuel counts remaining byte slots.
def put : Nat → Nat → List Nat
  | 0, _ => []
  | k+1, v => if v < 128 then [v] else (128 + v % 128) :: put k (v / 128)

def size : Nat → Nat → Nat
  | 0, _ => 0
  | k+1, v => if v < 128 then 1 else 1 + size k (v / 128)

inductive Result where
  | incomplete
  | invalid
  | done (used value : Nat)

-- Accumulate low groups on return. Truncate once at the UInt32 boundary.
def decode : Nat → List Nat → Result
  | 0, _ => .invalid
  | _+1, [] => .incomplete
  | k+1, b :: bs =>
    if b < 128 then .done 1 b else
    match decode k bs with
    | .done n v => .done (n+1) (b % 128 + 128*v)
    | r => r

def encode (v : UInt32) := put 5 v.toNat
def varint_size (v : UInt32) := size 5 v.toNat
def tryDecode (bs : List Nat) : Int × UInt32 :=
  match decode 5 bs with
  | .invalid => (-1, 0)
  | .incomplete => (0, 0)
  | .done n v => (n, UInt32.ofNat v)

private theorem spec (k v : Nat) (h : v < 128^k) (hk : 0 < k) :
    decode k (put k v) = .done (put k v).length v ∧
    (put k v).length = size k v ∧
    1 ≤ (put k v).length ∧ (put k v).length ≤ k ∧
    (∀ b ∈ put k v, b < 256) ∧
    ∀ n < (put k v).length, decode k ((put k v).take n) = .incomplete := by
  induction k generalizing v with
  | zero => omega
  | succ k ih =>
    by_cases hv : v < 128
    · simp [put, size, hv, decode]
      intros
      omega
    rw [Nat.pow_succ] at h
    have kp : 0 < k := by
      cases k with
      | zero => simp at h; omega
      | succ => omega
    obtain ⟨hd, hs, _, hl, hb, hp⟩ := ih (v/128) ((Nat.div_lt_iff_lt_mul (by decide)).mpr h) kp
    have cont : ¬128 + v % 128 < 128 := by omega
    simp only [put, size, ite_eq_right hv, List.length_cons]
    refine ⟨?_, by omega, by omega, by omega, ?_, ?_⟩
    · simp only [decode, ite_eq_right cont, hd]
      congr 1
      omega
    · simp only [List.mem_cons]
      rintro b (rfl | hm)
      · omega
      · exact hb b hm
    · rintro (_ | n) hn
      · rfl
      · simp [decode, cont, hp n (by omega)]

private theorem fits (v : UInt32) : v.toNat < 128^5 :=
  Nat.lt_trans v.toNat_lt (by decide)

theorem roundtrip (v : UInt32) :
    tryDecode (encode v) = (Int.ofNat (encode v).length, v) := by
  simp [tryDecode, encode, (spec 5 _ (fits v) (by decide)).1]

theorem length_size (v : UInt32) :
    (encode v).length = varint_size v ∧ 1 ≤ (encode v).length ∧
    (encode v).length ≤ 5 ∧ ∀ b ∈ encode v, b < 256 := by
  obtain ⟨_, a, b, c, d, _⟩ := spec 5 _ (fits v) (by decide)
  exact ⟨a,b,c,d⟩

theorem strict_prefix (v : UInt32) (n : Nat) (h : n < (encode v).length) :
    tryDecode ((encode v).take n) = (0, 0) := by
  obtain ⟨_, _, _, _, _, hp⟩ := spec 5 _ (fits v) (by decide)
  unfold tryDecode encode
  rw [hp n h]

end VarInt

namespace Position

def pack (x y z : Int) : Int :=
  x % 2^26 * 2^38 + z % 2^26 * 2^12 + y % 2^12

def signed (v half : Int) := if v ≥ half then v - 2*half else v

def unpack (v : Int) :=
  (signed (v / 2^38) (2^25), signed (v % 2^12) (2^11),
   signed (v / 2^12 % 2^26) (2^25))

theorem roundtrip (x y z : Int)
    (hx : -(2^25) ≤ x ∧ x < 2^25) (hy : -(2^11) ≤ y ∧ y < 2^11)
    (hz : -(2^25) ≤ z ∧ z < 2^25) :
    0 ≤ pack x y z ∧ pack x y z < 2^64 ∧ unpack (pack x y z) = (x,y,z) := by
  simp only [unpack, pack, signed, Prod.mk.injEq]
  omega

end Position

namespace Packing

-- Radix 2^b, least significant entry first. The bounds below ensure
-- addition of shifted digits has no carry into adjacent fields.
def digits (r : Nat) : Nat → (Nat → Nat) → Nat
  | 0, _ => 0
  | k+1, f => f 0 + r * digits r k (fun j => f (j+1))

private theorem digit_spec (r k : Nat) (hr : 0 < r) (f : Nat → Nat)
    (hf : ∀ j, f j < r) :
    digits r k f < r^k ∧ ∀ j < k, digits r k f / r^j % r = f j := by
  induction k generalizing f with
  | zero => simp [digits]
  | succ k ih =>
    obtain ⟨bound, get⟩ := ih (fun j => f (j+1)) (fun j => hf (j+1))
    rw [digits]
    constructor
    · rw [Nat.pow_succ, ← Nat.div_lt_iff_lt_mul hr]
      rw [Nat.add_mul_div_left _ _ hr, Nat.div_eq_of_lt (hf 0), Nat.zero_add]
      exact bound
    · rintro (_ | j) hj
      · rw [Nat.pow_zero, Nat.div_one, Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt (hf 0)]
      · rw [Nat.pow_succ', ← Nat.div_div_eq_div_mul, Nat.add_mul_div_left _ _ hr,
            Nat.div_eq_of_lt (hf 0), Nat.zero_add]
        exact get j (by omega)

def epl (b : Nat) := 64 / b
def longs (n b : Nat) := (n + epl b - 1) / epl b
def word (n b : Nat) (f : Nat → Nat) (l : Nat) :=
  digits (2^b) (epl b) fun j =>
    let i := l * epl b + j
    if i < n then f i else 0

def recovered (n b : Nat) (f : Nat → Nat) (i : Nat) : Prop :=
  i / epl b < longs n b ∧
  word n b f (i / epl b) < 2^64 ∧
  (word n b f (i / epl b) >>> ((i % epl b) * b)) &&& (2^b - 1) = f i

private theorem recover (n b : Nat) (hb : 4 ≤ b ∧ b ≤ 15)
    (f : Nat → Nat) (hf : ∀ j < n, f j < 2^b) (i : Nat) (hi : i < n) :
    recovered n b f i := by
  have he : 0 < epl b := Nat.div_pos (by omega) (by omega)
  have hr : 0 < 2^b := Nat.pow_pos (by decide)
  unfold recovered word
  constructor
  · unfold longs
    have h := Nat.mod_add_div (n + epl b - 1) (epl b)
    have hm := Nat.mod_lt (n + epl b - 1) he
    rw [Nat.div_lt_iff_lt_mul he, Nat.mul_comm]
    omega
  let g := fun j => if i / epl b * epl b + j < n then f (i / epl b * epl b + j) else 0
  have hg : ∀ j, g j < 2^b := by
    intro j
    unfold g
    split
    · exact hf _ ‹_›
    · exact hr
  obtain ⟨bound, get⟩ := digit_spec _ (epl b) hr g hg
  constructor
  · apply Nat.lt_of_lt_of_le bound
    rw [← Nat.pow_mul, Nat.mul_comm]
    exact Nat.pow_le_pow_right (by decide) (Nat.div_mul_le_self 64 b)
  · rw [Nat.and_two_pow_sub_one_eq_mod, Nat.shiftRight_eq_div_pow,
        Nat.mul_comm (i % epl b), Nat.pow_mul, get _ (Nat.mod_lt i he)]
    unfold g
    rw [Nat.mul_comm, Nat.add_comm, Nat.mod_add_div, ite_eq_left hi]

theorem section_entry (b : Nat) (hb : 4 ≤ b ∧ b ≤ 15)
    (f : Nat → Nat) (hf : ∀ j < 4096, f j < 2^b) (i : Nat) (hi : i < 4096) :
    recovered 4096 b f i := recover _ _ hb f hf i hi

theorem heightmap_entry (f : Nat → Nat) (hf : ∀ j < 256, f j < 2^9)
    (i : Nat) (hi : i < 256) : recovered 256 9 f i :=
  recover _ _ (by decide) f hf i hi

end Packing

namespace Palette

abbrev directBits : Nat := 15
abbrev maxState : Nat := 27945

-- Search upwards from bit zero, at most eight increments for n ≤ 256.
def bitsFor (n b : Nat) : Nat → Nat
  | 0 => b
  | k+1 => if 2^b < n then bitsFor n (b+1) k else b

def bpe (n : Nat) :=
  if n ≤ 1 then 0 else if n ≤ 256 then max 4 (bitsFor n 0 8) else directBits

theorem single (n : Nat) (h : n ≤ 1) : bpe n = 0 := by simp [bpe, h]

theorem indirect (n : Nat) (lo : 2 ≤ n) (hi : n ≤ 256) :
    bpe n = max 4 ((n-1).log2 + 1) ∧ n ≤ 2^(bpe n) := by
  have table : ∀ i : Fin 257, 2 ≤ i.val →
      bitsFor i.val 0 8 = (i.val-1).log2 + 1 := by decide +kernel
  have h := table ⟨n, by omega⟩ lo
  change bitsFor n 0 8 = _ at h
  simp only [bpe, ite_eq_right (show ¬ n ≤ 1 by omega), ite_eq_left hi, h]
  constructor
  · trivial
  · have ht := Nat.lt_log2_self (n := n-1)
    exact Nat.le_trans (show n ≤ 2^((n-1).log2 + 1) by omega)
      (Nat.pow_le_pow_right (by decide) (Nat.le_max_right _ _))

theorem direct (n : Nat) (h : 256 < n) : bpe n = directBits ∧ maxState < 2^(bpe n) := by
  simp [bpe, directBits, maxState, show ¬ n ≤ 1 by omega, Nat.not_le.mpr h]

end Palette
