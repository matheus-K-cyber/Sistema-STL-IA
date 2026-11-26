#ifndef ARQUIVO_HPP
#define ARQUIVO_HPP

#include <string>
#include <vector>

#include "Inventario.hpp"
#include "Personagem.hpp"

struct ResumoSave {
    int id;
    std::string nome;
};

class Arquivo {
public:
    explicit Arquivo(const std::string& caminho = "saves.txt");

    int salvar(const Personagem& personagem, const Inventario& inventario) const;
    std::vector<ResumoSave> listar() const;
    void carregar(int id, Personagem& personagem, Inventario& inventario) const;

private:
    std::string caminho;
};

#endif
