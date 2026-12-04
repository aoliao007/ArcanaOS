# ArcanaOS 官网 / Website

纯静态页面（HTML + CSS），没有构建步骤，可直接部署到 Cloudflare Pages、GitHub Pages 或腾讯 EdgeOne Pages。
Static HTML + CSS with no build step; deployable to Cloudflare Pages, GitHub Pages or EdgeOne Pages.

- 字体是子集化的 Cinzel 与 Noto Serif SC（SIL OFL-1.1，许可见 `fonts/`），自托管，不依赖 Google Fonts，国内也能加载。
  Subset Cinzel and Noto Serif SC (SIL OFL-1.1, see `fonts/`), self-hosted so it loads in mainland China.
- 改了页面文字后重新子集化中文字体 / After editing copy, re-subset the CJK font:
  `py -3 -m fontTools.subset NotoSerifSC.ttf --text-file=chars.txt --flavor=woff2 --output-file=fonts/notoserifsc-sub.woff2`
- 截图来自 `tools/sim/demo.sh`。/ Screenshots come from tools/sim/demo.sh.
- 网页刷机按钮在测试版发布前保持禁用。/ The flash button stays disabled until the first beta.
