<p align="center">
  <img src="sce_sys/icon0.png" width="128" alt="Eclipse PS5" />
</p>

<h1 align="center">Eclipse PS5</h1>

<p align="center">
  <strong>Streaming nativo de jogos do PC para o PlayStation 5 desbloqueado (até 4K 120 Hz, HEVC, VRR e DualSense)</strong>
</p>

<p align="center">
  <a href="https://github.com/shad0w77-code/eclipse-ps5/releases/latest">
    <img src="https://img.shields.io/github/v/release/shad0w77-code/eclipse-ps5?color=22D3EE&label=release&style=flat-square" alt="Release" />
  </a>
  <img src="https://img.shields.io/badge/plataforma-PS5%20Homebrew%20(PPSA99770)-0B1220?style=flat-square" alt="PS5 Homebrew" />
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/licen%C3%A7a-GPL--3.0--or--later-97C459?style=flat-square" alt="Licença GPL-3.0-or-later" />
  </a>
</p>

---

## Sobre o Eclipse PS5

O **Eclipse PS5** é a edição nativa para **PlayStation 5 com jailbreak** da família Eclipse (irmão do [Eclipse para Android e Android TV](https://github.com/shad0w77-code/eclipse)), construído sobre o excelente projeto open-source [ProsperoLight](https://github.com/BlackBearRevived/ProsperoLight) (GPL-3.0-or-later).

Ele roda **nativamente no sistema do PS5** (`Title ID: PPSA99770`) — sem modo de retrocompatibilidade de PS4 — aproveitando decodificação por hardware do console, saída de vídeo até 120 Hz com VRR e recursos exclusivos do DualSense.

## Principais recursos

- **Vídeo nativo de PS5:** decodificação por hardware **H.264** e **HEVC** (incluindo HDR10) via `VideoDec2` e `AGC`, com streaming em **1080p**, **1440p** e **4K**.
- **Alta taxa de quadros e VRR:** modos `30`, `60`, `90`, `120 FPS` (ou personalizado `30–120 FPS`), *frame pacing* configurável e suporte a **VRR (`Paced+VRR`)**.
- **PyroWave (opcional):** decodificador Vulkan em GPU com perfis SDR/HDR e `4:4:4` para hosts compatíveis.
- **DualSense completo:** até 4 controles DualSense com vibração háptica, gatilhos adaptativos, teclado virtual, modo mouse no controle e suporte a teclado/mouse USB.
- **Áudio:** saída Opus estéreo ou **5.1 surround** (48 kHz).
- **Visual Eclipse:** identidade própria (`PPSA99770`), tema escuro com destaque em ciano (`#0B1220` / `#22D3EE`) e dados salvos em `/data/eclipse` sem conflitar com outros clientes.
- **Wake-on-LAN:** acorde o seu PC pela rede local diretamente pela tela de computadores.

## Como instalar no PS5

> [!IMPORTANT]
> Requer um PS5 com ambiente homebrew compatível já ativo (como **etaHEN** + **itemzflow** / **Package Installer**). Este projeto não inclui nem executa jailbreak.

Na [página de Releases](https://github.com/shad0w77-code/eclipse-ps5/releases/latest) estão disponíveis dois formatos (instale **apenas um** deles, pois ambos registram o `Title ID` `PPSA99770`):

### Opção 1 — Instalar via `.pkg` (FPKG)
1. Baixe o arquivo **`PPSA99770.pkg`** na [última Release](https://github.com/shad0w77-code/eclipse-ps5/releases/latest).
2. Copie o `.pkg` para um pendrive (exFAT) ou envie via FTP para o PS5.
3. Instale normalmente pelo **Package Installer** (ou menu de Debug/etaHEN) do console.

### Opção 2 — Instalar via pasta homebrew (`.zip`)
1. Baixe e extraia o **`PPSA99770.zip`**.
2. Copie a pasta completa `PPSA99770/` para **`/data/homebrew/PPSA99770/`** no PS5 via FTP.
3. Atualize a lista de títulos no **itemzflow** / **Homebrew Launcher**.

### Conectando ao PC
1. No PC Windows, deixe o [Apollo](https://github.com/ClassicOldSong/Apollo) ou [Sunshine](https://github.com/LizardByte/Sunshine) rodando na mesma rede (cabo Ethernet recomendado para 4K 120 Hz).
2. Abra o **Eclipse** no PS5, selecione seu PC (ou adicione o IP manualmente) e digite o **PIN** exibido no console na interface web do Apollo/Sunshine.

## Atalhos durante o streaming

| Combinação no DualSense | Ação |
| :---: | :--- |
| `Touchpad (clique) + L1` | Encerrar transmissão e voltar ao menu |
| `Touchpad (clique) + R1` | Mostrar/ocultar overlay de desempenho |
| `Touchpad (clique) + Quadrado` | Alternar entre controle e modo mouse |
| `Touchpad (clique) + Triângulo` | Abrir/fechar teclado na tela |

**[Guia completo de uso →](docs/USER_GUIDE.md)** — instalação, pareamento, controles, configurações avançadas e solução de problemas.

## Compilação (CI e Linux/WSL)

- **GitHub Actions:** todo build taggeado em `.github/workflows/tooling.yml` executa a suíte de lint/testes e gera automaticamente `PPSA99770.pkg` (via `ps5-pkgkit`), `PPSA99770.zip` e `SHA256SUMS`.
- **Localmente (Linux ou WSL2 Ubuntu):**
  ```bash
  git submodule update --init --recursive
  make host-deps
  make app
  ```

## Créditos e Licença

- Baseado diretamente no [ProsperoLight](https://github.com/BlackBearRevived/ProsperoLight) criado por **BlackBearReloaded** e colaboradores (Nikita Dybov, KrisEnigma, Marcelo Cerqueira Jr., Brian Valente, anthonymelendez650).
- Utiliza [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c), [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), [ps5-homebrew-ui](https://github.com/BlackBearRevived/ps5-homebrew-ui), [ps5-opengl](https://github.com/BlackBearRevived/ps5-opengl) e [ps5-lapy-bootstrap](https://github.com/BlackBearRevived/ps5-lapy-bootstrap).
- Licenciado sob **GPL-3.0-or-later** — veja [LICENSE](LICENSE) e [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
