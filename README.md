# Nome do sistema

Atividade da Unidade 2 de Linguagem de Programação I. Leia `ENUNCIADO.md`
antes de começar.

Uma frase dizendo o que o sistema faz. A descrição completa está em
`DESCRICAO.md`.

Frase: armazenamento de itens e dinheiro, além de ser um gerente de peso e organizador autonomo.

## Arquivos

```text
.
├── AGENTS.md       regras que a IA lê antes de cada pedido
├── DESCRICAO.md    a descrição do sistema, escrita por você
├── ENUNCIADO.md    a atividade
├── PLANO.md        o plano feito com a IA (criado na etapa 3)
├── README.md       este arquivo
├── exemplos/       arquivos de entrada para testar
├── include/        um .hpp por classe
└── src/            um .cpp por classe, mais a interface
```

## Compilar e executar

```bash
g++ -std=c++11 -Wall -Wextra src/*.cpp -Iinclude -o sistema
./sistema
```

Se o comando mudar, atualize esta seção. Na correção eu vou usar o que
estiver escrito aqui.

## Onde uso a STL

Escreva esta seção sem IA. Para cada container ou algoritmo da STL que o
sistema usa: em que classe ele está, o que guarda, e por que você escolheu
ele e não outro.

| Onde | O quê | Por quê |
| ItemStack | Guarda os itens(em stacks) | Acesso facilitado aos elementos para qualquer 'ação' |
| Personagem | Gerenciamento de 'equipamento' | map é mais organizado e, dada a quantidade consideravel de dados, usar a 'tipagem'(não no sentido convencional de programação, mas algo desse programa) para localiza-lo é mais eficiente |
| Inventario | O list para 'geral', 1º map para as 6 abas e o 2º complementa com a organização interna delas | O list é pela escolha de organização cronologica escolhida, facilitando satisfazer o plano de organização da 'Aba geral'; 6 abas separadas por categorias, map acaba por se encaixar perfeitamento ao cenario pela sua organização natural que facilita a divisão por abas; cada aba está sujeita a itens diferentes, novamente um cenario em que map se encaixa pela sua natureza, além de permitir a organização com 'itens em stack' |
| | | |

## Como usei a IA

Escreva com as suas palavras:

- Modelo usado: 
Big Pickle e DeepSeek V4.1 Flash(opção: max).

- Um pedido que deu certo, e por que você acha que deu certo:
O pedido do PLANO.md feito com o DeepSeek, apesar de passar de 500 linhas, estava muito bem organizado, simples de ler e compreender, e eu acredito que deu certo pelas restrições postas no pedido em seguir fielmente o DESCRICAO.md e AGENTS.md, e por causa da qualidade do modelo.

- Um pedido que deu errado, o que veio errado e como você mudou o pedido:
A ultima analise do DESCRICAO.md, com a IA insistindo em erros que haviam sofrido correção, erros que mais soaram como perguntas da IA do que erros propriamente dito. Exigi(no pedido) separação clara sobre oque ela poderia resolver sozinha de forma simples e oque eu deveria fornecer(as que exigiam uma resposta minha de forma direta), e, após as respostas, que ela separasse uma secção com os tópicos que esclareciam o necessário(sinalizando que oram feitos puramente por IA).

- Uma coisa que a IA sugeriu e você recusou, e por quê:
Foi algo mais indireto onde, na primeira parte de PLANO.md ela não usou nenhum list ou map, recusei pois, além de ser um pré-requisito no documento do projeto, eu já tinha uma ideia de onde queria map's e list's dada a forma como planejei o projeto no DESCRICAO.md, pois list seria usado para adiantar organizações por 'cronologia' e a retirada seguindo o mesmo, e como fiz 'camadas' no Inventario(as abas, 'tipagens', categorias, raridades, sub tipos de categoria de armas e armadura e os consumiveis), o map seria perfeito para um gerenciamento mais tranquilo do sistema sem uma necessidade de um código mais complexo, usando ponteiros(de maps) como chave para facilitar as ações do sistema.

# Evolução

# Atualizações do sistema(adição do aluno) 
- O que pedi à IA: junto do prompt das propostas(no arquivo dessa adição da Unidade 3) pedi para ela analisar a adição que diz com o tópico '## ADIÇÃO ESPECIAL PARA SALVAMENTO E TRATAMENTO DE ERROS' onde detalho mais da ideia dessa evolução do sistema no geral e minhas ideias ao adaptar isso ao meu sistema de inventario.
- O que ela respondeu: suas propostas foram claras e até apontaram uma abertura em relação a trava de nomeação(tanto nome do personagem como dos itens), porém os maiores problemas eram com relação a clareza das sugestões das ideas tanto para o descrição.md como plano.md, onde a principio tentou encaixar toda mudança em um unico plano.

# Arquivo
- O que pedi à IA: um arquivo que conseguisse acessar os dados fundamentais para salvamento(e que apenas ele pudesse acessar arquivos e mexer neles) e poder tanto ler o arquivo de salvamento como escrever no arquivo de salvamento, e que o mesmo pudesse repassar oque havia dentro do arquivo, além de verificar cada dado para garantir que o "save" é verdadeiro.
- O que encontrei ao ler o código (ela fez o que eu pedi? algo veio
diferente?): Apesar dele ter feito oque pedi, ele usou ferramentas que eu não conhecia, mas, depois de pedir a explicação das que mais me deixaram em dúvida, dada a importancia dos metodos em que estavam(como: "c_str()", errno, ENOENT, "<cerrno>", std::ostringstream e std::ios::app), mas a explicação delas foi clara e entendi suas relevancias tanto para evitar que salvamentos sobrescrevam anteriores, como gerenciamento dos dados para repassar pro arquivo de save como lidar com situações de erro(onde até agiam em conjunto com throw), mas achei a escrita de alguns metodos(especialmente o responsavel por fazer a leitura e possibilitar pegar os dados salvos) confusas, mas o sistema só ficará completo na etapa 13(onde haverá possibilidade de carregar saves).

# Exceções
- O que pedi à IA: a implementação da etapa 11 que ficou responsável pelas exceções, complementando para que ela não mexesse em outros arquivos além do necessário. E as exceções vinheram antes de Arquivo para que o ambiente estivesse semi pronto para sua implementação.
- O que encontrei ao ler o código (onde lança, onde trata, o que o usuário vê): os erros são lançados para quando é passado uma quantia de dinheiro, ou de itens para descarte, abaixo do limite, onde são tratados na interface com os catchs(além do lançamento que stoi faz internamente e também é tratado), assim o usuario vê apenas o aviso de que o valor passado é inválido e deve passar um valor dentro dos limites(estes sendo mostrados, e no caso de descarte mostra o limite fixo normal, mas há um aviso quando o descarte passa a quantidade presente no inventário). Para todos os casos, também há o cancelamento da ação e seguimento normal do código.

# Revisão
- O que a IA apontou, e os dois problemas que corrigi: acabei por escolher 5 problemas que ela apontou(e ela apontou 9) por
achar eles realmente relevantes para o sistema: limitar os caracteres de "pesquisa, analise e seleção de item", descarte
direto para itens com uma unidade(antes ainda mostrava as opções de descarte, mesmo que o descarte fosse para um unico
item), o aviso de sobrecarga e inventario lotado ocorrerem simultaneamente(para que o usuario tenha noção de que não é
apenas um ou outro), adição do throw para o cenario do usuario tentar "ganhar" valores de 0 para baixo(antes apenas dava uma
saida silenciosa no sistema, e mesmo que a resposta do sistema seja a mesma, ao menos agora ele não ignora esse cenario), e
por fim a remoção do metodo que lidava com espaços(ignorando eles), pois agora os espaços não precisam ser ignorados.

- Um problema que a IA apontou e eu não corrigi, e por quê (ou, se ela só
acertou, uma coisa que ela errou): um "problema" que envolvia a analise de se dois itens são iguais ou não, pois o metodo
dava um erro, porem é um cenario extremamente especifico onde dois item tem o exato mesmo nome, mas um é meramente um
"unico" e o outro é um capacete, então acabei por recusar devido a ser algo não muito natural de alguém fazer, e meio sem
sentido. Além desse, recusei um que abordou um cenario onde o id dos saves chega no numero maxi suportado por "int", mas o
sistema é quem numera isso naturalmente, ou seja: o usuario não tem como ter o save 1 e save 2147483647(a não ser que mexa
diretamente no arquivos de saves). Neguei um que questiona a negação de dois blocos de saves iguais(motivo explicado antes
no cenario de um id ir ao limite). O ultimo eu neguei por envolver o rollback da troca de equipamentos, onde acredito que
ela apenas errou no apontamento(afirmou que o retorno de inventario.adicionarNaAba era ignorado), pois analisei e tudo
parecia em ordem, já que a maior parte dos valores eram passados/salvos por meio de ponteiros.
