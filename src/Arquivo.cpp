#include "Arquivo.hpp"

#include <algorithm>
#include <cerrno>
#include <fstream>
#include <list>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Calculadora.hpp"

namespace {

bool comecaCom(const std::string& linha, const std::string& prefixo) {
    return linha.size() >= prefixo.size()
        && linha.compare(0, prefixo.size(), prefixo) == 0;
}

std::vector<std::string> dividirCampos(const std::string& linha) {
    std::vector<std::string> campos;
    std::istringstream entrada(linha);
    std::string campo;
    while (std::getline(entrada, campo, ';')) {
        campos.push_back(campo);
    }
    if (!linha.empty() && linha[linha.size() - 1] == ';') {
        campos.push_back("");
    }
    return campos;
}

bool tentarConverterInteiro(const std::string& texto, int& valor) {
    if (texto.empty()) {
        return false;
    }
    long long acumulado = 0;
    for (std::string::size_type i = 0; i < texto.size(); ++i) {
        char caractere = texto[i];
        if (caractere < '0' || caractere > '9') {
            return false;
        }
        acumulado = acumulado * 10 + (caractere - '0');
        if (acumulado > 2147483647LL) {
            return false;
        }
    }
    valor = static_cast<int>(acumulado);
    return true;
}

int converterInteiro(const std::string& texto) {
    int valor = 0;
    if (!tentarConverterInteiro(texto, valor)) {
        throw std::invalid_argument(
            "Campo numerico invalido no arquivo de save.");
    }
    return valor;
}

bool idDoCabecalho(const std::string& linha, int& id) {
    std::vector<std::string> campos = dividirCampos(linha);
    if (campos.size() != 3 || campos[0] != "SAVE") {
        return false;
    }
    if (!tentarConverterInteiro(campos[1], id)) {
        return false;
    }
    return id > 0;
}

bool compararResumos(const ResumoSave& a, const ResumoSave& b) {
    return a.id < b.id;
}

void lerLinhas(const std::string& caminho, std::vector<std::string>& linhas,
               bool& existe) {
    errno = 0;
    std::ifstream entrada(caminho.c_str());
    if (!entrada.is_open()) {
        if (errno == ENOENT) {
            existe = false;
            return;
        }
        throw std::runtime_error(
            "Nao foi possivel abrir o arquivo de saves para leitura.");
    }
    existe = true;
    std::string linha;
    while (std::getline(entrada, linha)) {
        linhas.push_back(linha);
    }
    if (entrada.bad()) {
        throw std::runtime_error("Falha ao ler o arquivo de saves.");
    }
}

bool terminaComQuebraDeLinha(const std::string& caminho) {
    std::ifstream entrada(caminho.c_str(), std::ios::binary);
    if (!entrada.is_open()) {
        return true;
    }
    entrada.seekg(0, std::ios::end);
    std::streamoff tamanho = entrada.tellg();
    if (tamanho <= 0) {
        return true;
    }
    entrada.seekg(tamanho - 1, std::ios::beg);
    char ultimo = '\0';
    entrada.get(ultimo);
    if (!entrada) {
        return true;
    }
    return ultimo == '\n';
}

bool limiarValido(int limiar) {
    return limiar == 0 || limiar == 25 || limiar == 50 || limiar == 75
        || limiar == 100;
}

bool combinacaoItemValida(Categoria categoria, Efeito efeito,
                          Subtipo subtipo) {
    if (categoria == CATEGORIA_COMIDAS || categoria == CATEGORIA_POCOES) {
        if (efeito == EFEITO_NENHUM) {
            return false;
        }
        return subtipo == SUBTIPO_NENHUM;
    }
    if (efeito != EFEITO_NENHUM) {
        return false;
    }
    if (categoria == CATEGORIA_ARMAS) {
        return subtipo == SUBTIPO_ESPADA || subtipo == SUBTIPO_LANCA
            || subtipo == SUBTIPO_ARMA_PESADA
            || subtipo == SUBTIPO_ARCO_BESTA;
    }
    if (categoria == CATEGORIA_UNICOS) {
        return subtipo == SUBTIPO_NENHUM || subtipo == SUBTIPO_CAPACETE
            || subtipo == SUBTIPO_PEITORAL || subtipo == SUBTIPO_CALCA;
    }
    return subtipo == SUBTIPO_NENHUM;
}

struct DadosSave {
    int id;
    std::string nome;
    int pesoMaximo;
    int dinheiro;
    int ultimoLimiar;
    int capacidadeComum;
    int sobressalentes;
    std::map<Categoria, int> capacidades;
    std::list<ItemStack> stacks;
    std::vector<int> idsStacks;
    std::map<int, ItemStack*> porId;
    std::map<SlotEquipamento, int> equipadosPorSlot;
    std::map<int, bool> idsEquipados;

    DadosSave()
        : id(0), nome(), pesoMaximo(0), dinheiro(0), ultimoLimiar(0),
          capacidadeComum(0), sobressalentes(0), capacidades(), stacks(),
          idsStacks(), porId(), equipadosPorSlot(), idsEquipados() {
    }
};

void validarIdsUnicos(const std::vector<std::string>& linhas) {
    std::map<int, bool> vistos;
    for (std::vector<std::string>::size_type i = 0; i < linhas.size(); ++i) {
        if (!comecaCom(linhas[i], "SAVE;")) {
            continue;
        }
        std::vector<std::string> campos = dividirCampos(linhas[i]);
        if (campos.size() != 3) {
            continue;
        }
        int id = 0;
        if (!tentarConverterInteiro(campos[1], id) || id <= 0) {
            continue;
        }
        if (vistos.find(id) != vistos.end()) {
            throw std::runtime_error("Id de save repetido no arquivo.");
        }
        vistos[id] = true;
    }
}

void validarBloco(const std::vector<std::string>& linhas, int idAlvo,
                  DadosSave& dados) {
    if (linhas.size() < 11) {
        throw std::runtime_error("Bloco de save incompleto.");
    }

    std::vector<std::string>::size_type posicao = 0;
    std::vector<std::string> campos = dividirCampos(linhas[posicao]);
    if (campos.size() != 3 || campos[0] != "SAVE") {
        throw std::invalid_argument("Linha SAVE invalida.");
    }
    int id = converterInteiro(campos[1]);
    if (id <= 0) {
        throw std::invalid_argument("Id do save invalido.");
    }
    if (id != idAlvo) {
        throw std::runtime_error(
            "Bloco de save nao corresponde ao id pedido.");
    }
    if (!nomeValido(campos[2], 10, true)) {
        throw std::invalid_argument("Nome do personagem no save invalido.");
    }
    dados.id = id;
    dados.nome = campos[2];
    ++posicao;

    campos = dividirCampos(linhas[posicao]);
    if (campos.size() != 2 || campos[0] != "VERSAO") {
        throw std::invalid_argument("Linha VERSAO invalida.");
    }
    if (converterInteiro(campos[1]) != 1) {
        throw std::runtime_error("Versao de save incompativel.");
    }
    ++posicao;

    campos = dividirCampos(linhas[posicao]);
    if (campos.size() != 5 || campos[0] != "PERSONAGEM") {
        throw std::invalid_argument("Linha PERSONAGEM invalida.");
    }
    if (!nomeValido(campos[1], 10, true)) {
        throw std::invalid_argument("Nome do personagem invalido no save.");
    }
    if (campos[1] != dados.nome) {
        throw std::invalid_argument(
            "O nome em SAVE e em PERSONAGEM nao coincidem.");
    }
    dados.pesoMaximo = converterInteiro(campos[2]);
    dados.dinheiro = converterInteiro(campos[3]);
    dados.ultimoLimiar = converterInteiro(campos[4]);
    if (dados.pesoMaximo < 1 || dados.pesoMaximo > 100000) {
        throw std::invalid_argument("Peso maximo invalido no save.");
    }
    if (dados.dinheiro < 0 || dados.dinheiro > 9999) {
        throw std::invalid_argument("Dinheiro invalido no save.");
    }
    if (!limiarValido(dados.ultimoLimiar)) {
        throw std::invalid_argument("Ultimo limiar invalido no save.");
    }
    ++posicao;

    campos = dividirCampos(linhas[posicao]);
    if (campos.size() != 3 || campos[0] != "INVENTARIO") {
        throw std::invalid_argument("Linha INVENTARIO invalida.");
    }
    dados.capacidadeComum = converterInteiro(campos[1]);
    dados.sobressalentes = converterInteiro(campos[2]);
    if (dados.capacidadeComum < 10 || dados.capacidadeComum > 999) {
        throw std::invalid_argument("Capacidade comum invalida no save.");
    }
    if (dados.sobressalentes < 0
        || dados.sobressalentes > dados.capacidadeComum % 6) {
        throw std::invalid_argument("Sobressalentes invalidos no save.");
    }
    ++posicao;

    int somaCapacidades = 0;
    int capacidadeMinima = dados.capacidadeComum / 6;
    for (int i = 0; i < 6; ++i) {
        if (posicao >= linhas.size()) {
            throw std::invalid_argument("Faltam linhas ABA no save.");
        }
        campos = dividirCampos(linhas[posicao]);
        if (campos.size() != 3 || campos[0] != "ABA") {
            throw std::invalid_argument("Linha ABA invalida.");
        }
        int codigo = converterInteiro(campos[1]);
        int capacidade = converterInteiro(campos[2]);
        if (codigo != i) {
            throw std::invalid_argument("Ordem das abas invalida no save.");
        }
        if (capacidade < capacidadeMinima) {
            throw std::invalid_argument(
                "Capacidade de aba menor que o minimo no save.");
        }
        dados.capacidades[static_cast<Categoria>(codigo)] = capacidade;
        somaCapacidades += capacidade;
        ++posicao;
    }
    if (somaCapacidades + dados.sobressalentes != dados.capacidadeComum) {
        throw std::invalid_argument(
            "Soma das capacidades das abas invalida no save.");
    }

    long long somaPesos = 0;
    while (posicao < linhas.size()
           && comecaCom(linhas[posicao], "STACK;")) {
        campos = dividirCampos(linhas[posicao]);
        if (campos.size() < 8) {
            throw std::invalid_argument("Linha STACK incompleta no save.");
        }
        int idStack = converterInteiro(campos[1]);
        if (idStack <= 0) {
            throw std::invalid_argument("Id de stack invalido no save.");
        }
        if (dados.porId.find(idStack) != dados.porId.end()) {
            throw std::runtime_error("Id de stack repetido no save.");
        }
        const std::string& nomeItem = campos[2];
        if (!nomeValido(nomeItem, 99, false)) {
            throw std::invalid_argument("Nome de item invalido no save.");
        }
        int codigoCategoria = converterInteiro(campos[3]);
        int codigoRaridade = converterInteiro(campos[4]);
        int codigoEfeito = converterInteiro(campos[5]);
        int codigoSubtipo = converterInteiro(campos[6]);
        int quantidade = converterInteiro(campos[7]);
        if (codigoCategoria < 0 || codigoCategoria > 5) {
            throw std::invalid_argument("Categoria invalida no save.");
        }
        if (codigoRaridade < 0 || codigoRaridade > 2) {
            throw std::invalid_argument("Raridade invalida no save.");
        }
        if (codigoEfeito < 0 || codigoEfeito > 3) {
            throw std::invalid_argument("Efeito invalido no save.");
        }
        if (codigoSubtipo < 0 || codigoSubtipo > 7) {
            throw std::invalid_argument("Subtipo invalido no save.");
        }
        if (quantidade <= 0 || quantidade > 30) {
            throw std::invalid_argument("Quantidade invalida no save.");
        }
        if (campos.size()
            != static_cast<std::vector<std::string>::size_type>(
                   8 + quantidade)) {
            throw std::invalid_argument(
                "Numero de pesos nao confere com a quantidade no save.");
        }
        Categoria categoria = static_cast<Categoria>(codigoCategoria);
        Raridade raridade = static_cast<Raridade>(codigoRaridade);
        Efeito efeito = static_cast<Efeito>(codigoEfeito);
        Subtipo subtipo = static_cast<Subtipo>(codigoSubtipo);
        if (!combinacaoItemValida(categoria, efeito, subtipo)) {
            throw std::invalid_argument(
                "Combinacao de categoria, efeito e subtipo invalida no save.");
        }
        Item identidade(nomeItem, 1, categoria, raridade, efeito, subtipo);
        if (quantidade > identidade.limiteStack()) {
            throw std::invalid_argument(
                "Quantidade acima do limite de stack no save.");
        }
        ItemStack pilha;
        for (int i = 0; i < quantidade; ++i) {
            int peso = converterInteiro(campos[8 + i]);
            if (peso < 1 || peso > 100000) {
                throw std::invalid_argument(
                    "Peso de unidade invalido no save.");
            }
            somaPesos += peso;
            if (somaPesos > dados.pesoMaximo) {
                throw std::invalid_argument(
                    "Soma dos pesos ultrapassa o peso maximo no save.");
            }
            Item unidade(nomeItem, peso, categoria, raridade, efeito, subtipo);
            if (!pilha.adicionar(unidade)) {
                throw std::invalid_argument(
                    "Unidades incompativeis dentro do stack no save.");
            }
        }
        dados.stacks.push_back(pilha);
        ItemStack* ponteiro = &dados.stacks.back();
        dados.porId[idStack] = ponteiro;
        dados.idsStacks.push_back(idStack);
        ++posicao;
    }

    while (posicao < linhas.size()
           && comecaCom(linhas[posicao], "EQUIPADO;")) {
        campos = dividirCampos(linhas[posicao]);
        if (campos.size() != 3) {
            throw std::invalid_argument("Linha EQUIPADO invalida no save.");
        }
        int codigoSlot = converterInteiro(campos[1]);
        int idStack = converterInteiro(campos[2]);
        if (codigoSlot < 0 || codigoSlot > 3) {
            throw std::invalid_argument("Slot invalido no save.");
        }
        SlotEquipamento slot = static_cast<SlotEquipamento>(codigoSlot);
        if (dados.equipadosPorSlot.find(slot)
            != dados.equipadosPorSlot.end()) {
            throw std::invalid_argument("Slot equipado repetido no save.");
        }
        if (dados.idsEquipados.find(idStack) != dados.idsEquipados.end()) {
            throw std::invalid_argument(
                "Id de stack equipado repetido no save.");
        }
        std::map<int, ItemStack*>::const_iterator encontrado =
            dados.porId.find(idStack);
        if (encontrado == dados.porId.end()) {
            throw std::runtime_error(
                "Equipamento referencia um id de stack inexistente no save.");
        }
        SlotEquipamento slotItem = SLOT_ARMA;
        if (!encontrado->second->identidade().slotEquipamento(slotItem)
            || slotItem != slot) {
            throw std::invalid_argument(
                "Equipamento incompativel com o slot no save.");
        }
        dados.equipadosPorSlot[slot] = idStack;
        dados.idsEquipados[idStack] = true;
        ++posicao;
    }

    if (posicao >= linhas.size() || linhas[posicao] != "FIM") {
        throw std::runtime_error("Bloco de save sem FIM.");
    }
    ++posicao;
    if (posicao != linhas.size()) {
        throw std::invalid_argument("Linhas extras dentro do bloco de save.");
    }

    std::map<Categoria, int> contagem;
    int totalNaoEquipados = 0;
    for (std::vector<int>::size_type i = 0; i < dados.idsStacks.size(); ++i) {
        int idStack = dados.idsStacks[i];
        if (dados.idsEquipados.find(idStack) != dados.idsEquipados.end()) {
            continue;
        }
        Categoria categoria =
            dados.porId.at(idStack)->identidade().getCategoria();
        ++contagem[categoria];
        ++totalNaoEquipados;
        if (contagem[categoria] > dados.capacidades[categoria]) {
            throw std::invalid_argument("Aba acima da capacidade no save.");
        }
    }
    if (totalNaoEquipados > dados.capacidadeComum) {
        throw std::invalid_argument(
            "Stacks comuns acima da capacidade no save.");
    }

    int pesoTotal = static_cast<int>(somaPesos);
    int limiarCalculado =
        Calculadora::limiarPeso(pesoTotal, dados.pesoMaximo);
    if (limiarCalculado != dados.ultimoLimiar) {
        throw std::invalid_argument(
            "Ultimo limiar nao confere com o peso total no save.");
    }
}

}

Arquivo::Arquivo(const std::string& caminho) : caminho(caminho) {
}

int Arquivo::salvar(const Personagem& personagem,
                    const Inventario& inventario) const {
    std::vector<std::string> linhas;
    bool existe = false;
    lerLinhas(caminho, linhas, existe);

    int maiorId = 0;
    for (std::vector<std::string>::size_type i = 0; i < linhas.size(); ++i) {
        int id = 0;
        if (idDoCabecalho(linhas[i], id) && id > maiorId) {
            maiorId = id;
        }
    }
    int novoId = maiorId + 1;

    std::ostringstream bloco;
    bloco << "SAVE;" << novoId << ';' << personagem.getNome() << '\n'
          << "VERSAO;1\n"
          << "PERSONAGEM;" << personagem.getNome() << ';'
          << personagem.getPesoMaximo() << ';'
          << personagem.getDinheiro() << ';'
          << personagem.getUltimoLimiar() << '\n'
          << "INVENTARIO;" << inventario.getCapacidadeComum() << ';'
          << inventario.getSobressalentes() << '\n';
    for (int i = 0; i < 6; ++i) {
        Categoria categoria = static_cast<Categoria>(i);
        bloco << "ABA;" << i << ';'
              << inventario.getCapacidadeAba(categoria) << '\n';
    }

    std::map<const ItemStack*, int> ids;
    const std::list<ItemStack>& geral = inventario.listarGeral();
    int idStack = 1;
    for (std::list<ItemStack>::const_iterator it = geral.begin();
         it != geral.end(); ++it, ++idStack) {
        const ItemStack& pilha = *it;
        if (pilha.quantidade() <= 0) {
            throw std::runtime_error(
                "Ha um stack vazio no inventario; o save foi cancelado.");
        }
        const Item& item = pilha.identidade();
        bloco << "STACK;" << idStack << ';' << item.getNome() << ';'
              << static_cast<int>(item.getCategoria()) << ';'
              << static_cast<int>(item.getRaridade()) << ';'
              << static_cast<int>(item.getEfeito()) << ';'
              << static_cast<int>(item.getSubtipo()) << ';'
              << pilha.quantidade();
        const std::vector<Item>& unidades = pilha.getUnidades();
        for (std::vector<Item>::size_type i = 0; i < unidades.size(); ++i) {
            bloco << ';' << unidades[i].getPeso();
        }
        bloco << '\n';
        ids[&pilha] = idStack;
    }

    for (int i = 0; i < 4; ++i) {
        SlotEquipamento slot = static_cast<SlotEquipamento>(i);
        const ItemStack* equipado = personagem.getEquipado(slot);
        if (equipado == 0) {
            continue;
        }
        std::map<const ItemStack*, int>::const_iterator encontrado =
            ids.find(equipado);
        if (encontrado == ids.end()) {
            throw std::runtime_error(
                "Um item equipado nao foi encontrado na aba geral;"
                " o save foi cancelado.");
        }
        bloco << "EQUIPADO;" << i << ';' << encontrado->second << '\n';
    }
    bloco << "FIM\n";

    std::ofstream saida(caminho.c_str(), std::ios::app);
    if (!saida.is_open()) {
        throw std::runtime_error(
            "Nao foi possivel abrir o arquivo de saves para escrita.");
    }
    if (existe && !terminaComQuebraDeLinha(caminho)) {
        saida << '\n';
    }
    saida << bloco.str();
    saida.flush();
    if (!saida) {
        saida.close();
        throw std::runtime_error("Falha ao escrever no arquivo de saves.");
    }
    saida.close();
    if (saida.fail()) {
        throw std::runtime_error("Falha ao fechar o arquivo de saves.");
    }
    return novoId;
}

std::vector<ResumoSave> Arquivo::listar() const {
    std::vector<std::string> linhas;
    bool existe = false;
    lerLinhas(caminho, linhas, existe);
    std::vector<ResumoSave> resumos;
    if (!existe) {
        return resumos;
    }
    for (std::vector<std::string>::size_type i = 0; i < linhas.size(); ++i) {
        if (!comecaCom(linhas[i], "SAVE;")) {
            continue;
        }
        std::vector<std::string> campos = dividirCampos(linhas[i]);
        if (campos.size() != 3) {
            continue;
        }
        int id = 0;
        if (!tentarConverterInteiro(campos[1], id) || id <= 0) {
            continue;
        }
        ResumoSave resumo;
        resumo.id = id;
        resumo.nome = campos[2];
        resumos.push_back(resumo);
    }
    std::sort(resumos.begin(), resumos.end(), compararResumos);
    return resumos;
}

void Arquivo::carregar(int id, Personagem& personagem,
                       Inventario& inventario) const {
    std::vector<std::string> linhas;
    bool existe = false;
    lerLinhas(caminho, linhas, existe);
    if (!existe) {
        throw std::runtime_error("Arquivo de saves nao encontrado.");
    }

    validarIdsUnicos(linhas);

    std::vector<std::string> bloco;
    bool encontrado = false;
    std::vector<std::string>::size_type i = 0;
    while (i < linhas.size()) {
        if (!comecaCom(linhas[i], "SAVE;")) {
            ++i;
            continue;
        }
        std::vector<std::string>::size_type fim = i + 1;
        bool temFim = false;
        while (fim < linhas.size()) {
            if (comecaCom(linhas[fim], "SAVE;")) {
                break;
            }
            if (linhas[fim] == "FIM") {
                temFim = true;
                break;
            }
            ++fim;
        }
        if (temFim) {
            int idBloco = 0;
            if (idDoCabecalho(linhas[i], idBloco) && idBloco == id) {
                bloco.assign(linhas.begin() + i, linhas.begin() + fim + 1);
                encontrado = true;
                break;
            }
            i = fim + 1;
        } else {
            i = fim;
        }
    }
    if (!encontrado) {
        throw std::runtime_error("Save nao encontrado.");
    }

    std::vector<std::string> blocoLimpo;
    for (std::vector<std::string>::size_type j = 0; j < bloco.size(); ++j) {
        if (!bloco[j].empty()) {
            blocoLimpo.push_back(bloco[j]);
        }
    }

    DadosSave dados;
    validarBloco(blocoLimpo, id, dados);

    personagem.limpar();
    inventario.limpar();
    inventario.restaurarConfiguracao(dados.capacidadeComum,
                                     dados.sobressalentes,
                                     dados.capacidades);

    std::map<int, ItemStack*> restaurados;
    std::list<ItemStack>::const_iterator pilha = dados.stacks.begin();
    for (std::vector<int>::size_type j = 0; j < dados.idsStacks.size();
         ++j, ++pilha) {
        int idStack = dados.idsStacks[j];
        bool equipado =
            dados.idsEquipados.find(idStack) != dados.idsEquipados.end();
        ItemStack* copia = inventario.restaurarStack(*pilha, equipado);
        restaurados[idStack] = copia;
    }
    for (std::map<SlotEquipamento, int>::const_iterator it =
             dados.equipadosPorSlot.begin();
         it != dados.equipadosPorSlot.end(); ++it) {
        std::map<int, ItemStack*>::const_iterator encontradoRestaurado =
            restaurados.find(it->second);
        if (encontradoRestaurado != restaurados.end()) {
            personagem.restaurarEquipado(it->first,
                                         encontradoRestaurado->second);
        }
    }
    for (int categoria = 0; categoria < 6; ++categoria) {
        inventario.ordenarAba(static_cast<Categoria>(categoria));
    }
    personagem.restaurarDados(dados.nome, dados.pesoMaximo, dados.dinheiro,
                              dados.ultimoLimiar);
    personagem.atualizarPeso(inventario.pesoTotal());
}
