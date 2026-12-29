# Chord Code 2.0: visual

Tudo do visual do Chord Code 2.0 num lugar só: o conceito que o Ed aprovou, as telas do plugin, o kit de marca e as peças de divulgação.

## Identidade

- **Ideia:** um plugin clean, na linha de Output, Ozone e FabFilter. Fundo quase preto, um destaque só (laranja) e cor só onde ela diz alguma coisa.
- **Destaque:** laranja `#FF5A0A` → `#FF9F3C` → `#FF8C3A` (gradiente), marca `#FF7A12`, claro `#FF8C3A`, âmbar `#FFB23D`.
- **Função dos acordes**, que é a cor do acorde em todo lugar:
  - tônica `#FF7A12` (repouso);
  - subdominante `#E6B26A` (areia, afasta);
  - dominante `#FF5470` (rosa, tensão).
- **Fundos:**
  - `#0B0D11` fundo;
  - `#0F1217` painel;
  - `#12151B` / `#181C24` superfícies;
  - bordas `#262B36` / `#1C2028`.
- **Texto:** `#F2F4F8`, `#9AA3B2`, `#5F6878`.
- **Fonte:** Inter (400, 600, 700, 800), embutida no plugin. Caixa alta só em rótulos e botões.
- **Família Audio Makers:** mesmas cores neutras e mesmos componentes em todos os Code. Só o destaque muda: Chord laranja, Melody turquesa → roxo, Bass verde-limão.

Lista completa em [kit/cores/cores.txt](kit/cores/cores.txt) e [kit/cores/cores.css](kit/cores/cores.css). O guia de marca de 9 páginas é o [guia-de-marca.pdf](guia-de-marca.pdf).

## Pastas

| Pasta | O que tem |
|---|---|
| `conceitos/` | Conceitos v1, v2 e v3 (27/12). O v3 é o aprovado e virou o 2.0. Em `conceitos/fonte/` estão os HTML que geram os PNGs (`node shot.cjs`). |
| `telas/` | Prints do plugin como está hoje: tela principal, 8 compassos, Jazz, R&B, Trap, FX, configurações, em 3 tamanhos de janela. |
| `comercial/` | Imagem comercial estilo Output, com a fonte HTML. |
| `kit/logo/` | Logo e ícone em SVG (texto em curvas) e PNG: fundo escuro, claro, branco e preto. |
| `kit/interface/` | Telas em 4x, telas com sombra em fundo transparente e 17 recortes (GERAR, knobs, faixa de acordes, painel do acorde, FX...). |
| `kit/pecas-prontas/` | Post do feed, story, banner, thumbnail do YouTube e anúncio do FX. |
| `kit/fundos/` | Fundos com o brilho laranja em 6 tamanhos. |
| `kit/textos/` | Frases, números e descrições prontas. |
| `kit/editaveis/` | HTML e scripts que geram as peças, o guia e os logos. |
| `landing/` | Prévia da landing page v38 (computador e celular). |

## Como gerar de novo

- **Prints do plugin:** com o build Linux, rode `xvfb-run -a chordcode_audio_tests <pasta>`. Com `CC_SNAPSHOT_SCALE=4` antes do comando, sai em 4x.
- **Peças e guia:** abra os HTML de `kit/editaveis/` e renderize com Playwright (`render.cjs`). Os logos saem do `gerar-logos.py` (Inter Bold em curvas via fontTools).

## Atenção

- As telas de `kit/` são de 28/12, antes do botão LINK e da camada Separado. As de `telas/` já mostram os dois.
- A fonte Inter não está aqui (licença OFL, baixe em rsms.me/inter ou no Google Fonts). Ela está completa no zip do kit.
