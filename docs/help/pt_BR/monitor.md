# Monitor do Sistema

O Monitor do Sistema mostra em tempo real o uso de CPU, memória, ZFS ARC, rede, sistemas de arquivos e processos no Freesbee.

## Telas

### Recursos
- **CPU** exibe a utilização geral nos últimos 60 segundos, uso de kernel/sistema, médias de carga (load average) e barras por núcleo.
- **Memória** separa memória **Ativa** de aplicativos, cache **ZFS ARC**, memória **Reservada** (Wired) do kernel e memória **Livre**, além do uso de swap. No FreeBSD, o ZFS ARC é descontado das páginas reservadas para não ser contado duas vezes.
- **Rede** acompanha as taxas de download e upload na interface de rede ativa principal.
- **Sistemas de Arquivos** resume os principais datasets e volumes montados. Clique em **Ver todos** para abrir a lista completa.

### Processos
- Filtre processos em tempo real por nome, usuário, nome da jail ou PID (`Ctrl+F`).
- Alterne entre **Meus Processos** e **Todos**.
- Clique nos cabeçalhos das colunas (**Processo**, **CPU %**, **Memória**, **PID**) para alterar a ordenação.
- No FreeBSD, processos dentro de uma jail exibem o nome e o JID na coluna **Jail**.
- Selecione um processo do seu próprio usuário para enviar **Encerrar Processo** (`SIGTERM`) ou **Forçar Encerramento** (`SIGKILL`) após confirmação. O Monitor do Sistema nunca eleva privilégios e não envia sinais para processos de outros usuários.

### Sistemas de Arquivos
- Lista os sistemas de arquivos montados (como datasets ZFS, partições UFS e tmpfs) com barras de uso, espaço utilizado e espaço disponível.

## Atalhos de Teclado

| Atalho | Ação |
| --- | --- |
| `Ctrl+1` | Abrir Recursos |
| `Ctrl+2` | Abrir Processos |
| `Ctrl+3` | Abrir Sistemas de Arquivos |
| `Ctrl+F` | Focar no filtro de processos |
| `Ctrl+R` | Atualizar agora |
| `Ctrl+P` | Pausar ou retomar atualizações |
| `F1` | Abrir Ajuda |
| `Ctrl+Q` | Sair |
