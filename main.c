#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GPS.H"

void limparBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int main() {
    Grafo *gps = criarGrafo(32);
    if (gps == NULL) {
        printf("Erro critico ao inicializar o sistema!\n");
        return 1;
    }

    carregarDados(gps, ARQUIVO_DADOS);
    for (int i = 0; i < gps->numCidades; i++) {
        char *sep = strchr(gps->cidades[i].nome, ';');
        if (sep != NULL) {
            *sep = '\0';
        }
    }

    int opcao, origem, destino, idCriado;
    float distancia;
    char nome[TAM_NOME];

    do {
        printf("\nSISTEMA DE CAMINHOS MINIMOS\n");
        printf("1  - Cadastrar cidade\n");
        printf("2  - Remover cidade\n");
        printf("3  - Cadastrar estrada via dupla (peso > 0)\n");
        printf("4  - Cadastrar conexao direcionada (origem -> destino, aceita negativo)\n");
        printf("5  - Listar cidades e conexoes\n");
        printf("6  - Calcular menor caminho (Dijkstra)\n");
        printf("7  - Calcular menor caminho (Bellman-Ford / ciclo negativo)\n");
        printf("8  - Comparar Dijkstra x Bellman-Ford\n");
        printf("9  - Salvar dados em arquivo\n");
        printf("10 - Carregar dados (capitais ou digite 364 para todas as cidades)\n");
        printf("11 - Alterar cidade ou estrada\n");
        printf("0  - Sair\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            limparBuffer();
            opcao = -1;
        } else {
            limparBuffer();
        }

        switch (opcao) {
            case 1:
                printf("Digite o nome da cidade: ");
                if (fgets(nome, sizeof(nome), stdin) != NULL) {
                    nome[strcspn(nome, "\n")] = '\0';
                    idCriado = cadastrarCidade(gps, nome);
                    if (idCriado != -1) {
                        printf("Cidade '%s' cadastrada com ID [%d].\n", nome, idCriado);
                    }
                }
                break;

            case 2: {
                if (gps->numCidades == 0) {
                    printf("Nenhuma cidade cadastrada para remover!\n");
                    break;
                }
                int tipoRemocao = 0;
                printf("Remover por [1] ID ou [2] Nome? ");
                if (scanf("%d", &tipoRemocao) != 1) {
                    limparBuffer();
                    printf("Opcao de remocao invalida!\n");
                    break;
                }
                limparBuffer();

                if (tipoRemocao == 1) {
                    listarCidades(gps);
                    int idRemover = -1;
                    printf("Digite o ID da cidade a remover: ");
                    if (scanf("%d", &idRemover) == 1) {
                        limparBuffer();
                        removerCidade(gps, idRemover, 1);
                    } else {
                        limparBuffer();
                        printf("ID invalido!\n");
                    }
                } else if (tipoRemocao == 2) {
                    printf("Digite o nome da cidade a remover: ");
                    if (fgets(nome, sizeof(nome), stdin) != NULL) {
                        nome[strcspn(nome, "\n")] = '\0';
                        removerCidadePorNome(gps, nome, 1);
                    }
                } else {
                    printf("Opcao de remocao invalida!\n");
                }
                break;
            }

            case 3:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades antes de criar estradas!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                printf("Digite a distancia (km): ");
                scanf("%f", &distancia);
                limparBuffer();
                cadastrarEstrada(gps, origem, destino, distancia, 1);
                break;

            case 4:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades antes de criar conexoes!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                printf("Digite o peso (distancia, tempo ou custo - aceita negativo): ");
                scanf("%f", &distancia);
                limparBuffer();
                cadastrarEstradaDirecionada(gps, origem, destino, distancia, 1);
                break;

            case 5:
                listarRede(gps);
                break;

            case 6:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades para calcular rotas!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                limparBuffer();
                executarDijkstra(gps, origem, destino, 0);
                break;

            case 7:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades para calcular rotas!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                limparBuffer();
                executarBellmanFord(gps, origem, destino);
                break;

            case 8:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades para comparar!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                limparBuffer();
                compararAlgoritmos(gps, origem, destino);
                break;

            case 9:
                salvarDados(gps, ARQUIVO_DADOS);
                break;

            case 10: {
                char busca[32];
                printf("Digite '364' para mostrar todas as cidades ou ENTER para capitais: ");
                if (fgets(busca, sizeof(busca), stdin) != NULL) {
                    busca[strcspn(busca, "\n")] = '\0';
                }

                char *arquivoAlvo = (strcmp(busca, "364") == 0) ? "dados_gps_364.txt" : ARQUIVO_DADOS;
                if (carregarDados(gps, arquivoAlvo)) {
                    for (int i = 0; i < gps->numCidades; i++) {
                        char *sep = strchr(gps->cidades[i].nome, ';');
                        if (sep != NULL) {
                            *sep = '\0';
                        }
                    }
                }
                break;
            }

            case 11: {
                int tipoAlteracao = 0;
                printf("Alterar [1] Nome de cidade ou [2] Estrada? ");
                if (scanf("%d", &tipoAlteracao) != 1) {
                    limparBuffer();
                    printf("Opcao de alteracao invalida!\n");
                    break;
                }
                limparBuffer();

                if (tipoAlteracao == 1) {
                    if (gps->numCidades == 0) {
                        printf("Nenhuma cidade cadastrada para alterar!\n");
                        break;
                    }
                    listarCidades(gps);
                    int idAlterar = -1;
                    printf("Digite o ID da cidade a alterar: ");
                    if (scanf("%d", &idAlterar) != 1) {
                        limparBuffer();
                        printf("ID invalido!\n");
                        break;
                    }
                    limparBuffer();
                    printf("Digite o novo nome da cidade: ");
                    if (fgets(nome, sizeof(nome), stdin) != NULL) {
                        nome[strcspn(nome, "\n")] = '\0';
                        alterarNomeCidade(gps, idAlterar, nome, 1);
                    }
                } else if (tipoAlteracao == 2) {
                    if (gps->numCidades < 2) {
                        printf("Cadastre pelo menos 2 cidades antes de alterar estradas!\n");
                        break;
                    }
                    listarRede(gps);
                    int viaDupla = 1;
                    printf("Tipo de conexao: [1] Via dupla ou [2] Direcionada (origem -> destino)? ");
                    if (scanf("%d", &viaDupla) != 1) {
                        limparBuffer();
                        printf("Opcao invalida!\n");
                        break;
                    }
                    limparBuffer();
                    if (viaDupla != 1 && viaDupla != 2) {
                        printf("Opcao invalida!\n");
                        break;
                    }
                    int ehViaDupla = (viaDupla == 1) ? 1 : 0;
                    printf("Digite o ID da cidade de origem: ");
                    if (scanf("%d", &origem) != 1) {
                        limparBuffer();
                        printf("ID invalido!\n");
                        break;
                    }
                    printf("Digite o ID da cidade de destino: ");
                    if (scanf("%d", &destino) != 1) {
                        limparBuffer();
                        printf("ID invalido!\n");
                        break;
                    }
                    printf("Digite a nova distancia/peso: ");
                    if (scanf("%f", &distancia) != 1) {
                        limparBuffer();
                        printf("Valor invalido!\n");
                        break;
                    }
                    limparBuffer();
                    alterarEstrada(gps, origem, destino, distancia, ehViaDupla, 1);
                } else {
                    printf("Opcao de alteracao invalida!\n");
                }
                break;
            }

            case 0:
                printf("Encerrando sistema GPS...\n");
                break;

            default:
                printf("Opcao invalida!\n");
                break;
        }
    } while (opcao != 0);

    liberarGrafo(gps);

    return 0;
}