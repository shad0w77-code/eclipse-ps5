<p align="center">
  <img src="sce_sys/icon0.png" width="128" alt="Eclipse PS5" />
</p>

<h1 align="center">Eclipse PS5</h1>

<p align="center">
  <strong>Streaming nativo de jogos do PC para o PlayStation 5 desbloqueado — com perfis rápidos, velocímetro UDP, overlay em 3 níveis e Bitrate Advisor</strong>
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

O **Eclipse PS5** (`Title ID: PPSA99770`, pasta de dados `/data/eclipse`) é a edição nativa para **PlayStation 5 com jailbreak** da família Eclipse — trazendo os recursos exclusivos do [Eclipse para Android / Android TV](https://github.com/shad0w77-code/eclipse) sobre a base nativa de alto desempenho do [ProsperoLight](https://github.com/BlackBearRevived/ProsperoLight) (GPL-3.0-or-later).

## Recursos exclusivos do Eclipse no PS5

- **Velocímetro de rede em tempo real (UDP `48100`):** teste direto da sua rede local entre o PS5 e o PC (usando `tools/host/eclipse-helper.ps1`) com ponteiro animado em Mbps, medição de Ping/Jitter, bateria em degraus (`20 → 150 Mbps`) e aplicação automática de resolução/codec/bitrate recomendada.
- **Overlay de desempenho em 3 níveis (`Touchpad + R1`):**
  1. **Mínimo:** pílula translúcida com indicador colorido de saúde, FPS e latência total estimada.
  2. **Compacto (centralizado no topo):** barra fina em vidro com FPS, Mbps, rede (`ms`), decode (`ms`), perda (%), codec e tag HDR.
  3. **Detalhado:** cartão translúcido com 4 indicadores (Decode, Rede, Banda, Perda), curva suave de frametime e escala automática **2× em 4K**.
- **Teclado virtual em vidro (`Touchpad + △`):** 6 fileiras completas com **`ESC`**, **`F1–F12`**, **`DEL`**, **`TAB`**, **`SHIFT`/`CTRL`/`ALT`** fixáveis em âmbar, **`WIN`**, **`SPACE`**, **`ALT+F4`**, setas direcionais, **`HOME`**, **`END`**, **`BACK`**, **`ENTER`** e **`FECHAR`**.
- **Bitrate Advisor opcional:** monitora perda de pacotes e engasgos (com opção de desativar avisos de limite de rede em Configurações).
- **Perfis Eclipse em 1 clique:**
  - **Qualidade:** *Equilibrado (1080p60)*, *Alto (1440p60)*, *Ultra (4K HDR)*, *Competitivo (1440p120)* e *Economia (1080p H.264)*.
  - **Latência:** *Equilibrado* (V-Sync + Paced), *Responsivo* (sem V-Sync + Unpaced) e *VRR Fluido* (`Paced+VRR Smooth`).
- **Base nativa de PS5:** `VideoDec2` H.264/HEVC (HDR10), **PyroWave** RADV, até 120 Hz com VRR, áudio Opus estéreo e **5.1 surround**, DualSense completo (hápticos + gatilhos adaptativos), Wake-on-LAN e visualização em tempo real.

## Como instalar no PS5

> [!IMPORTANT]
> Requer um PS5 com ambiente homebrew compatível já ativo (**etaHEN** + **itemzflow** / **Package Installer**). Este projeto não inclui nem executa jailbreak.

Na [página de Releases](https://github.com/shad0w77-code/eclipse-ps5/releases/latest) estão disponíveis dois formatos (instale **apenas um** deles):

### Opção 1 — Instalar via `.pkg` (FPKG)
1. Baixe **`PPSA99770.pkg`** na [última Release](https://github.com/shad0w77-code/eclipse-ps5/releases/latest).
2. Copie o `.pkg` para um pendrive exFAT (ou envie via FTP) e instale pelo **Package Installer** / **etaHEN**.

### Opção 2 — Instalar via pasta homebrew (`.zip`)
1. Extraia **`PPSA99770.zip`** e copie `PPSA99770/` para **`/data/homebrew/PPSA99770/`**.
2. Atualize a biblioteca no **itemzflow**.

### Opcional — Ativar o Velocímetro UDP no Windows
Para usar o botão **Testar rede** apontando para o PC Windows, execute uma vez no PowerShell do PC:
```powershell
.\tools\host\install-helper.ps1
```
Isso registra o `Eclipse Helper` na porta **UDP 48100** e abre a regra no firewall do Windows.

## Como funciona e como usar (Resumo rápido)

1. **No PC:** abra o **Solaris** (recomendado), **Apollo** ou **Sunshine**. Após parear o PS5, confira na aba **PIN / Clients** se o PS5 tem permissão para iniciar aplicativos e controlar entrada (evita erro `403 Permission denied`). Para reconhecimento nativo como **DualSense (PS5)** no Solaris, selecione **Solaris Virtual Gamepad (`vhf`)** em Entrada.
2. **No PS5 (Pareamento):** na aba **PCs**, selecione o PC detectado (ou adicione pelo IPv4), clique em **Parear este PC** e digite o PIN na interface web do Apollo/Sunshine.
3. **Teste de rede (opcional):** em **Jogos → Testar rede** (ou **Configurações → Eclipse → Testar rede**), rode o Velocímetro UDP para descobrir o bitrate ideal e clique em **Aplicar**.
4. **Perfis rápidos:** em **Configurações → Eclipse**, escolha um **Perfil de qualidade** (*Equilibrado*, *Alto 1440p*, *Ultra 4K HDR*, *Competitivo 120* ou *Economia*) e um **Modo de latência**. Para **4K 60 FPS**, recomenda-se **50–80 Mbps** com **Pipeline = Clássico**.
5. **Jogar:** abra a aba **Jogos**, escolha **Desktop** ou um jogo e pressione **X**.

## Como ativar as métricas e o overlay em 3 níveis

- **Durante o jogo (ao vivo):** segure o **clique do Touchpad + R1** (`Touchpad + R1`) para alternar na hora:
  `Desligado → Mínimo (pílula FPS + latência) → Compacto (barra com ping, decode e perda) → Detalhado (painel completo + gráfico colorido) → Desligado`
- **Sempre ativo desde o início:** vá em **Configurações → Diagnóstico** e ative **Mostrar estatísticas ao iniciar a transmissão**, depois escolha o nível padrão em **Configurações → Eclipse → Estilo do overlay** (*Mínimo*, *Compacto* ou *Detalhado*).

## Atalhos durante o streaming

| Combinação no DualSense | Ação |
| :---: | :--- |
| `Touchpad (clique) + L1` | Encerrar transmissão e voltar ao menu |
| `Touchpad (clique) + R1` | Ciclar overlay: Desligado → Mínimo → Compacto → Detalhado |
| `Touchpad (clique) + Quadrado` | Alternar entre controle e modo mouse |
| `Touchpad (clique) + Triângulo` | Abrir/fechar teclado virtual em vidro (com `F1–F12`) |
| `Touchpad (clique) + Bolinha (○)` | Enviar `Alt+F4` para fechar o jogo |
| `Touchpad (clique) + L3` / `R3` | Enviar Back / Guide para o PC |

- **[Tutorial completo em Português (instalação, métricas, perfis e logs via FTP) →](docs/TUTORIAL_PTBR.md)**
- **[English User Guide →](docs/USER_GUIDE.md)** — installation, pairing, controls, advanced settings and troubleshooting.

## Compilação (CI e Linux/WSL)

- **GitHub Actions:** `.github/workflows/tooling.yml` executa toda a suíte de lint/testes e gera `PPSA99770.pkg`, `PPSA99770.zip` e `SHA256SUMS`.
- **Localmente (Linux ou WSL2 Ubuntu):**
  ```bash
  git submodule update --init --recursive
  make host-deps
  make app
  ```

## Créditos e Licença

- Baseado no [ProsperoLight](https://github.com/BlackBearRevived/ProsperoLight) criado por **BlackBearReloaded** e colaboradores (Nikita Dybov, KrisEnigma, Marcelo Cerqueira Jr., Brian Valente, anthonymelendez650).
- Recursos **Eclipse** (Velocímetro UDP, Overlay em 3 níveis, Perfis rápidos e Bitrate Advisor) portados do [Eclipse Android](https://github.com/shad0w77-code/eclipse).
- Utiliza [moonlight-common-c](https://github.com/moonlight-stream/moonlight-common-c), [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), [ps5-homebrew-ui](https://github.com/BlackBearRevived/ps5-homebrew-ui), [ps5-opengl](https://github.com/BlackBearRevived/ps5-opengl) e [ps5-lapy-bootstrap](https://github.com/BlackBearRevived/ps5-lapy-bootstrap).
- Licenciado sob **GPL-3.0-or-later** — veja [LICENSE](LICENSE) e [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
