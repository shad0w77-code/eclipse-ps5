# Guia Completo do Eclipse PS5 (Português)

[← Voltar ao README](../README.md) · [English User Guide](USER_GUIDE.md) · [Performance Guide](PERFORMANCE_GUIDE.md)

Este tutorial explica como funciona o **Eclipse PS5** (`Title ID: PPSA99770`, pasta de dados `/data/eclipse`), como instalar e configurar o PC e o PS5 corretamente, como usar os perfis e o velocímetro de rede, como ativar o **overlay de métricas em 3 níveis** e como resolver os problemas mais comuns.

---

## 1. Como funciona o Eclipse PS5

O Eclipse PS5 transforma seu **PlayStation 5 desbloqueado** em um cliente nativo de streaming para jogos e área de trabalho do seu PC via rede local (LAN):

```text
+-----------------------------------+            Rede Local (Cabo / LAN)            +----------------------------------------+
|  PC Windows / Linux               |  ==========================================> |  PS5 (Eclipse PPSA99770)               |
|  - Apollo ou Sunshine (host)      |   Vídeo H.264 / HEVC / PyroWave + Áudio      |  - VideoDec2 nativo (zero-copy AGC)    |
|  - Encoder GPU (NVENC/AMF/QSV)    |  <========================================== |  - DualSense (hápticos, gatilhos, giro)|
|  - [Opcional] Eclipse Helper UDP  |   Controle, teclado/mouse e ping UDP 48100   |  - Overlay 3 níveis + Bitrate Advisor  |
+-----------------------------------+                                              +----------------------------------------+
```

1. **No PC**, o **Apollo** (recomendado) ou **Sunshine** captura a tela ou um **Virtual Display**, codifica o vídeo na GPU em tempo real e envia pela rede local para o PS5 (portas TCP/UDP `47984–48010`).
2. **No PS5**, o Eclipse recebe o fluxo e decodifica diretamente no hardware dedicado de vídeo do console (**VideoDec2** com apresentação zero-copy **AGC**, ou **PyroWave** via GPU RADV), devolvendo comandos do DualSense (incluindo vibração háptica, gatilhos adaptativos, touchpad e sensores de movimento).
3. **Opcionalmente**, o serviço **`Eclipse Helper`** no Windows escuta a porta **UDP `48100`** para o PS5 medir ping, jitter e largura de banda real em degraus (`20 → 150 Mbps`) pelo **Velocímetro de rede**.

---

## 2. Pré-requisitos e Instalação

### No PlayStation 5
- PS5 com ambiente homebrew compatível ativo (**etaHEN** + **Package Installer** ou **itemzflow**).
- Conexão por **cabo Ethernet (LAN)** tanto no PC quanto no PS5 é altamente recomendada (especialmente para 1440p, 4K ou 120 FPS).
- Instale **apenas um** dos pacotes disponíveis na [página de Releases](https://github.com/shad0w77-code/eclipse-ps5/releases/latest):
  - **Opção A (`.pkg`):** copie `PPSA99770.pkg` para um pendrive exFAT (ou envie via FTP) e instale pelo **Package Installer** / **etaHEN**.
  - **Opção B (`.zip`):** extraia `PPSA99770.zip` e copie a pasta inteira `PPSA99770/` para **`/data/homebrew/PPSA99770/`** (o executável deve ficar em `/data/homebrew/PPSA99770/eboot.bin`). Depois atualize a lista no **itemzflow**.

> [!WARNING]
> Não mantenha o `.pkg` e a pasta `/data/homebrew/PPSA99770/` instalados ao mesmo tempo, pois registros duplicados podem abrir uma versão antiga. Ao atualizar de uma versão anterior, os seus dados ficam preservados em `/data/eclipse/`.

### No PC (Apollo ou Sunshine)
1. Instale o [**Apollo**](https://github.com/ClassicOldSong/Apollo) (recomendado, com suporte nativo a *Virtual Display*) ou [**Sunshine**](https://github.com/LizardByte/Sunshine).
2. Certifique-se de que o Apollo/Sunshine esteja rodando e acessível na rede privada do Windows (firewall liberado).
3. **(Importante para Apollo — evitar erro `NVHTTP 403 Permission denied`):**
   - Após parear o PS5 com o PIN, abra a interface web do Apollo no navegador (`https://localhost:47990`), vá em **PIN / Clients** (Clientes Pareados), clique no cliente do PS5 e verifique se as permissões **Launch applications**, **View streams**, **Gamepad / Mouse / Keyboard input** estão habilitadas para ele (especialmente se você usa **Virtual Display**).
4. **Opcional — Instalar o Eclipse Helper para o Velocímetro (`UDP 48100`):**
   No Windows, abra o PowerShell na pasta do repositório e execute:
   ```powershell
   .\tools\host\install-helper.ps1
   ```
   O script cria uma tarefa agendada (`EclipseHelper`), libera a porta **UDP `48100`** no Firewall do Windows e inicia o helper em segundo plano.

---

## 3. Como usar passo a passo

### Passo 1 — Parear com o PC
1. Abra o **Eclipse PS5** no console.
2. Na aba **PCs**, aguarde seu PC aparecer automaticamente na lista (ou selecione **Adicionar PC** e digite o IPv4 do PC, ex.: `192.168.0.54`).
3. Escolha **Parear este PC** e anote o PIN de 4 dígitos exibido na tela.
4. No PC, abra a aba **PIN** do Apollo/Sunshine, digite o PIN e confirme.
5. Depois de pareado, o PS5 salva o certificado e o endereço MAC do PC — permitindo inclusive usar **Acordar PC (Wake-on-LAN)** quando ele estiver desligado/suspenso (se habilitado na BIOS/placa de rede).

### Passo 2 — Testar a rede com o Velocímetro UDP
Antes de escolher o bitrate máximo, teste sua rede local real entre o PS5 e o PC:
1. Com o `Eclipse Helper` rodando no Windows, vá em **Jogos → Testar rede** (ou **Configurações → Eclipse → Testar rede**).
2. O velocímetro animado mede em ~5 segundos:
   - **Ping** e **Jitter** (10 pacotes `PING`/`PONG`).
   - **Banda real** em degraus de **20 → 50 → 80 → 120 → 150 Mbps**.
3. Ao terminar, clique em **Aplicar** para gravar automaticamente a resolução, codec e bitrate recomendados para o seu link.

### Passo 3 — Escolher Perfis Rápidos ou Ajuste Manual
Em **Configurações → Eclipse**, você pode configurar tudo em 1 clique:

- **Perfil de qualidade:**
  | Perfil | Resolução | FPS | Codec | Bitrate | HDR |
  | :--- | :---: | :---: | :---: | :---: | :---: |
  | **Equilibrado** *(padrão ideal)* | 1080p | 60 FPS | HEVC | 30 Mbps | Desligado |
  | **Alto (1440p)** | 1440p | 60 FPS | HEVC | 50 Mbps | Desligado |
  | **Ultra (4K HDR)** | 2160p | 60 FPS | HEVC | 80 Mbps | Ligado |
  | **Competitivo (120)** | 1440p | 120 FPS | HEVC | 70 Mbps | Desligado |
  | **Economia** | 1080p | 60 FPS | H.264 | 15 Mbps | Desligado |
- **Modo de latência:**
  - **Equilibrado:** V-Sync ligado + *Paced* (imagem sem rasgos e movimento suave).
  - **Responsivo:** V-Sync desligado + *Unpaced* (menor atraso possível para jogos competitivos).
  - **VRR Fluido:** V-Sync ligado + *Paced+VRR* com perfil *Smooth* (para TVs/monitores HDMI 2.1 com VRR ativo no PS5).

> [!TIP]
> **Recomendação para 4K 60 FPS no PS5:** mantenha **Pipeline = Clássico** (`Configurações → Pipeline`) e **Bitrate entre 50 e 80 Mbps**. Em 4K60 HEVC, `100+ Mbps` ou `Pipeline Adaptativo` pode saturar o decodificador do PS5 dependendo da complexidade da cena e causar queda de FPS (`decode-limited`).

### Passo 4 — Iniciar e encerrar uma transmissão
1. Vá para a aba **Jogos**, selecione **Desktop**, **Playnite** ou o jogo desejado e aperte **X**.
2. Para voltar ao launcher mantendo o jogo aberto no PC, aperte **`Touchpad (clique) + L1`**.
3. Para encerrar também o jogo no PC, volte na aba **Jogos** e aperte **Quadrado** (**Parar aplicativo**).

### Passo 5 — Bitrate Advisor pós-sessão
Em transmissões com mais de **2 minutos**, o Eclipse registra perda de pacotes, bitrate efetivo e engasgos segundo a segundo. Se detectar gargalo na rede ou margem confortável para melhorar a qualidade, ele exibe um aviso ao voltar ao menu sugerindo reduzir (-20%) ou aumentar (+25%) o bitrate em 1 clique.

---

## 4. Como ativar e ler as Métricas / Overlay em 3 níveis

Por padrão, as estatísticas começam **desligadas** (`Desligado`) para manter a tela limpa. Há **duas formas** de ativar:

### Forma 1 — Ao vivo durante o jogo (rápido)
Durante qualquer transmissão, clique no **botão do Touchpad** (afunde o touchpad até dar clique) junto com **R1**:

> **`Touchpad (clique) + R1`** → cicla entre: **Desligado → Mínimo → Compacto → Detalhado → Desligado**

- Essa troca acontece na hora, sem fechar nem reiniciar a transmissão.

### Forma 2 — Sempre ativo ao iniciar o streaming
1. Abra **Configurações** (botão `Options` ou aba `Configurações`).
2. Vá até a seção **Diagnóstico** e marque **`Mostrar estatísticas ao iniciar a transmissão`** (`Ligado`).
3. Suba até a seção **Eclipse → Estilo do overlay** e escolha qual nível deve abrir automaticamente:
   - **Mínimo** (nível 1)
   - **Compacto** (nível 2)
   - **Detalhado** (nível 3)

### O que aparece em cada nível

| Nível | Tamanho | O que exibe |
| :---: | :---: | :--- |
| **1. Mínimo** | Pílula pequena (`320×28`) | Barra ciano lateral + **bolinha de saúde** (verde/âmbar/vermelha), **FPS exibido** e **latência total estimada** (`~X ms`). |
| **2. Compacto** | Barra horizontal (`832×28`) | Bolinha de saúde + `FPS | net Xms | dec X.Xms | ~Xms total | Bitrate (M) | loss X.X% | Codec (H264/HEVC/Pyro + HDR)`. |
| **3. Detalhado** | Painel completo (`832×220`) | Resolução/FPS/Codec/HDR/Saída HDMI/Modo de pacing, FPS **recebido / decodificado / exibido**, rede (`RTT ± jitter`, latência do host PC, filas), tempos de decodificação/apresentação, perda de rede/decodificador, bitrate atual/alvo, **engasgos** e **gráfico de ritmo de quadros (0–50 ms)** com barras coloridas. |

### Como interpretar as cores e números
- **Bolinha de saúde / Barras do gráfico:**
  - **Verde:** transmissão saudável (`< 0,5%` de perda, FPS próximo do alvo, ritmo `< 22 ms`).
  - **Âmbar/Amarelo:** alerta leve (FPS abaixo do alvo, `RTT > 20 ms`, latência estimada `> 30 ms` ou quadro entre `22–34 ms`).
  - **Vermelho:** perda de rede (`> 0,5%`) ou pico severo de engasgo (`>= 35 ms`).
- **`net Xms` vs `~Xms`:** `net` é o ping RTT; a latência total estimada soma encoding do host + metade do RTT + tempo de decodificação no PS5.
- **`dec X.Xms`:** tempo médio do hardware `VideoDec2` do PS5 para decodificar cada quadro. Em **60 FPS**, cada quadro precisa ficar abaixo de **16,6 ms** (em **120 FPS**, abaixo de **8,3 ms**). Se `dec` encostar nesses valores, reduza o bitrate ou mude para **1440p** / **Pipeline Clássico**.

---

## 5. Atalhos completos do DualSense

### No Launcher (Menu)
| Botão | Ação |
| :---: | :--- |
| **Direcional / Analógico esquerdo** | Navegar entre PCs, jogos e configurações |
| **X (Cruz)** | Selecionar, parear, iniciar jogo ou confirmar |
| **O (Bola)** | Voltar / ir para a aba PCs |
| **Segurar O (Bola) por 2s na aba PCs** | Fechar o Eclipse PS5 completamente |
| **Quadrado** | Parar aplicativo que está rodando no PC |
| **Triângulo** | Procurar PCs novamente na rede |
| **L1 / R1** | Trocar abas (`PCs`, `Jogos`, `Configurações`, `Sobre`) |
| **Options** | Abrir `Configurações` rapidamente |

### Durante a Transmissão
| Combinação | Ação |
| :---: | :--- |
| **`Touchpad (clique) + L1`** | Encerrar transmissão e voltar ao menu |
| **`Touchpad (clique) + R1`** | Alternar/ciclar overlay de métricas (Níveis 1 → 2 → 3 → Desligado) |
| **`Touchpad (clique) + Quadrado`** | Alternar entre modo Controle e modo Mouse |
| **`Touchpad (clique) + Triângulo`** | Abrir/fechar teclado virtual na tela |
| **`Touchpad (clique) + L3`** | Enviar botão Back/Select para o PC |
| **`Touchpad (clique) + R3`** | Enviar botão Guide (Xbox/Steam) para o PC |

---

## 6. Solução de Problemas e Logs via FTP

### Erro `403 Permission denied` ao abrir Desktop ou Virtual Display no Apollo
- **Causa:** o cliente PS5 recém-pareado ainda não tem permissão concedida no Apollo.
- **Solução:** abra a interface web do Apollo (`https://localhost:47990`) no PC → **PIN / Clients** → edite o dispositivo do PS5 e ative todas as permissões de transmissão e entrada necessárias.

### Stream fecha sozinho ou mostra erro `failed` após alguns segundos
- **Causa 1 (corrigida nesta versão 1.0.0):** quadros-chave (IDR) muito grandes em **4K 60 FPS a 100 Mbps** podiam ultrapassar `1024` fragmentos de rede e disparar falha `-30` (`Native decoder failed: reason=1 code=ffffffe2`). Atualize para o `PPSA99770.pkg` mais recente.
- **Causa 2 (saturação do decodificador em 4K 100 Mbps):** mesmo sem encerrar, se o jogo ficar lento ou travando a `35–45 FPS`, confira nos logs ou no overlay se `dec` passou de `16 ms`. Use **50–80 Mbps** em 4K60 (ou o perfil **Alto 1440p / 50 Mbps**) e mantenha **Pipeline = Clássico**.

### Velocímetro diz que o Eclipse Helper não foi encontrado
- Verifique se executou `.\tools\host\install-helper.ps1` no Windows como administrador ou usuário local.
- Confirme se o serviço/processo `eclipse-helper.ps1` está escutando na porta **UDP `48100`** e se a rede do Windows está marcada como **Perfil Privado** (não Público).

### Como coletar os logs do PS5 via FTP para diagnóstico
O Eclipse grava automaticamente todos os logs detalhados em **`/data/eclipse/logs/`**:
- `debug-trace.txt` e `debug-trace.prev.txt` — linha do tempo completa de conexão, decodificador, FPS e erros.
- `performance-last.json` — resumo em JSON da última sessão (latências médias/p95/p99 e diagnóstico de gargalo).
- `prosperolight-launcher.log` — logs da interface do launcher e shaders.

Com o servidor FTP do PS5 ligado (normalmente porta `2121`), você pode baixar pelo terminal do Windows:
```powershell
curl.exe -s "ftp://IP_DO_PS5:2121/data/eclipse/logs/debug-trace.txt" -o debug-trace.txt
curl.exe -s "ftp://IP_DO_PS5:2121/data/eclipse/logs/performance-last.json" -o performance-last.json
```
