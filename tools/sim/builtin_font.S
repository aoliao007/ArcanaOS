/* 中文：把内置字体嵌进模拟器，符号名与 ESP-IDF EMBED_FILES 相同。/ English: Embed the builtin font with ESP-IDF EMBED_FILES symbol names. */
    .section .rdata
    .global _binary_builtin_ttf_start
    .global _binary_builtin_ttf_end
_binary_builtin_ttf_start:
    .incbin "main/assets/builtin.ttf"
_binary_builtin_ttf_end:
    .byte 0
