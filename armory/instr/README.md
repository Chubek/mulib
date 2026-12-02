# Assembly templates

Each `syntax` string describes the assembly printed for one operation variant.
Literal text is preserved, including punctuation and the escaped newline and
tab sequences `\n` and `\t`. Operand declaration order does not affect
substitution. Repeated fields refer to the same operand.

| Field | Meaning | QBE |
|---|---|---|
| `{rs1}`, `{rs2}` | First and second inputs | `%0`, `%1` |
| `{rd}` | Result | `%=` |
| `{scratch}` | Backend-selected temporary shared across the expansion | `%?` |
| `{suffix}` | Value-class suffix at this position in the mnemonic | `%k` |
| `{rs1:mem}` | Print the first input as a memory address | `%M0` |
| `{rd:i8}` | Print the low byte of the result register | `%B=` |

An unqualified operand uses the instruction's default view. Integer views
`i8 i16 i32 i64` correspond to QBE's `B H W L`. Floating-point views
`f32 f64` correspond to `S D`. Views specify how to print an operand.
They do not perform conversions or specify signedness.

For value classes `w l s d`, AMD64 suffixes are `l q ss sd`. RV64 uses
`w`, an empty string, `s`, and `d` respectively. Any dot is literal.
ARM64 uses register views instead.

## AMD64 two-address operations

```
two_address = commutative;
syntax = "add{suffix} {rs2}, {rd}";
```

Both modes initialize `rd` from `rs1` if necessary. With `commutative`
(QBE `+`), swap the inputs first if `rd` already holds `rs2`. With
`ordered` (QBE `-`), preserve input order. The backend must resolve any
overlap that would destroy `rs2` before copying. Without this field,
the template requests no automatic copy or swap.

## Checking and exporting

Run `python3 qbe_templates.py amd64.isa` from this directory to check
operand references and print tab-separated operation names and legacy QBE
templates. Variants stay in file order and string escapes remain intact.

The checker covers template structure only. Existing register classes,
aliases, encodings and variant selectors require separate validation before
using these descriptions to generate machine code.
