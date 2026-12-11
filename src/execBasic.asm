SECTION code_user
PUBLIC _execBasic

; NextZXOS API constants
DEFC IDE_BASIC = $01C0
DEFC M_P3DOS   = $94

; BASIC system variables
DEFC SYSVAR_ERR_NR = $5C3A

; ==============================================================================
; uint8_t execBasic(const uint8_t* pCommand) __z88dk_fastcall;
; ------------------------------------------------------------------------------
; Execute BASIC statement(s) via the builtin interpreter 
; ==============================================================================
; Errorcodes:
; https://explorer.specnext.dev/documentation/manual/rev3-ce/chapter/appendix-b
; ==============================================================================
_execBasic:

  ; HL = address of tokenized BASIC command

  exx

  ld de, IDE_BASIC      ; IDE_BASIC
  ld c, 0               ; RAM bank 0

  rst $08
  defb M_P3DOS          ; M_P3DOS

  ld a, (SYSVAR_ERR_NR) ; ERR_NR
  inc a                 ; $FF ("OK") becomes 0
  ld l, a
  ld h, 0

  ret
