#include "Personagem.hpp"

#include <sstream>
#include <stdexcept>

#include "Calculadora.hpp"

AlertaPeso::AlertaPeso()
    : mudou(false), aumento(false), limiar(0), cansaco(false) {
}

Personagem::Personagem(const std::string& nomePersonagem,
                       int pesoMaximoPersonagem, int dinheiroInicial)
    : nome(nomePersonagem), pesoMaximo(pesoMaximoPersonagem),
      dinheiro(dinheiroInicial), ultimoLimiar(0), equipados() {
}

void Personagem::limpar() {
    equipados.clear();
    nome.clear();
    pesoMaximo = 0;
    dinheiro = 0;
    ultimoLimiar = 0;
}

const std::string& Personagem::getNome() const {
    return nome;
}

int Personagem::getPesoMaximo() const {
    return pesoMaximo;
}

int Personagem::getDinheiro() const {
    return dinheiro;
}

int Personagem::getUltimoLimiar() const {
    return ultimoLimiar;
}

int Personagem::ganharDinheiro(int valor) {
    if (valor <= 0) {
        throw std::invalid_argument(
            "Valor invalido para ganhar: o valor deve ser maior que zero.");
    }
    int dinheiroFinal = dinheiro;
    int excedente = Calculadora::somarDinheiro(dinheiro, valor, dinheiroFinal);
    dinheiro = dinheiroFinal;
    return excedente;
}

void Personagem::gastarDinheiro(int valor) {
    if (valor <= 0) {
        throw std::invalid_argument(
            "Valor invalido para gastar: o valor deve ser maior que zero.");
    }
    int dinheiroFinal = dinheiro;
    if (!Calculadora::gastarDinheiro(dinheiro, valor, dinheiroFinal)) {
        std::ostringstream mensagem;
        mensagem << "Saldo insuficiente: o personagem possui " << dinheiro
                 << " moedas e tentou gastar " << valor
                 << ". A acao foi bloqueada.";
        throw std::invalid_argument(mensagem.str());
    }
    dinheiro = dinheiroFinal;
}

AlertaPeso Personagem::atualizarPeso(int pesoAtual) {
    AlertaPeso alerta;
    int novoLimiar = Calculadora::limiarPeso(pesoAtual, pesoMaximo);
    alerta.limiar = novoLimiar;

    if (novoLimiar == ultimoLimiar) {
        return alerta;
    }

    alerta.mudou = true;
    alerta.aumento = novoLimiar > ultimoLimiar;
    if (alerta.aumento) {
        alerta.limiar =
            Calculadora::maiorLimiarAlcancado(ultimoLimiar, novoLimiar);
        alerta.cansaco = novoLimiar >= 100;
    } else {
        alerta.limiar =
            Calculadora::menorLimiarUltrapassado(novoLimiar, ultimoLimiar);
    }

    ultimoLimiar = novoLimiar;
    return alerta;
}

void Personagem::restaurarDados(const std::string& nomePersonagem,
                                int pesoMaximoPersonagem, int dinheiroRestaurado,
                                int ultimoLimiarRestaurado) {
    nome = nomePersonagem;
    pesoMaximo = pesoMaximoPersonagem;
    dinheiro = dinheiroRestaurado;
    ultimoLimiar = ultimoLimiarRestaurado;
}

void Personagem::restaurarEquipado(SlotEquipamento slot, ItemStack* pilha) {
    if (pilha != 0) {
        equipados[slot] = pilha;
    }
}

ItemStack* Personagem::getEquipado(SlotEquipamento slot) const {
    std::map<SlotEquipamento, ItemStack*>::const_iterator it =
        equipados.find(slot);
    if (it == equipados.end()) {
        return 0;
    }
    return it->second;
}

void Personagem::trocarEquipado(SlotEquipamento slot, ItemStack* pilha) {
    if (pilha == 0) {
        equipados.erase(slot);
        return;
    }
    equipados[slot] = pilha;
}

ItemStack* Personagem::removerEquipado(SlotEquipamento slot) {
    std::map<SlotEquipamento, ItemStack*>::iterator it = equipados.find(slot);
    if (it == equipados.end()) {
        return 0;
    }
    ItemStack* pilha = it->second;
    equipados.erase(it);
    return pilha;
}

int Personagem::quantidadeEquipados() const {
    return static_cast<int>(equipados.size());
}
