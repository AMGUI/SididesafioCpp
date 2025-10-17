#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <limits>
#include <filesystem> // Necessário para criar diretórios e manipulação de caminhos

// O namespace 'fs' da STL para facilitar o uso de funções de sistema de arquivos.
namespace fs = std::filesystem;

// ---------------------------------------------------------------------
// 1. ESTRUTURA DE DADOS (Objeto Evento)
// ---------------------------------------------------------------------
struct Event {
    long long timestamp;
    int eventCode;
    int userId;
    int processId;
    std::string processName;

    // Construtor
    Event(long long ts, int ec, int uid, int pid, const std::string& name)
        : timestamp(ts), eventCode(ec), userId(uid), processId(pid), processName(name) {}
};

// ---------------------------------------------------------------------
// 2. FUNÇÕES DE I/O E PROCESSAMENTO
// ---------------------------------------------------------------------

/**
 * Função utilitária para dividir uma string (equivalente a String.split() em Java).
 * @param s A string a ser dividida.
 * @param delimiter O caractere delimitador (neste caso, '|').
 * @return Um vetor de strings contendo as partes.
 */
std::vector<std::string> split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    // Usa std::stringstream para facilitar a leitura delimitada
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        // Ignora o cabeçalho e espaços vazios
        if (token.empty()) continue;
        tokens.push_back(token);
    }
    return tokens;
}

/**
 * Lê o arquivo de entrada e faz o parsing de todas as linhas em objetos Event.
 * @param fullInputPath Caminho completo para o arquivo de entrada.
 * @return Um vetor de objetos Event.
 */
std::vector<Event> readEvents(const std::string& fullInputPath) {
    std::vector<Event> events;
    std::ifstream inputFile(fullInputPath);
    std::string line;

    if (!inputFile.is_open()) {
        std::cerr << "ERRO: Não foi possível abrir o arquivo: " << fullInputPath << std::endl;
        return events;
    }

    // Ignora a primeira linha (cabeçalho)
    std::getline(inputFile, line);

    while (std::getline(inputFile, line)) {
        if (line.empty()) continue;

        std::vector<std::string> parts = split(line, '|');

        // Garante que a linha tenha o número esperado de partes
        if (parts.size() < 5) {
            std::cerr << "Aviso: Linha ignorada por formato inválido: " << line << std::endl;
            continue;
        }

        try {
            // Conversão de tipos de string para numérico
            long long timestamp = std::stoll(parts[0]);
            int eventCode = std::stoi(parts[1]);
            int userId = std::stoi(parts[2]);
            int processId = std::stoi(parts[3]);
            std::string processName = parts[4];

            events.emplace_back(timestamp, eventCode, userId, processId, processName);
        } catch (const std::exception& e) {
            std::cerr << "Erro de conversão de dados na linha: " << line << " (" << e.what() << ")" << std::endl;
        }
    }
    return events;
}

/**
 * Agrupa os eventos em uma estrutura hierárquica.
 * Map<Nome do Processo, Map<Código do Evento, Vector<Event>>>
 */
std::map<std::string, std::map<int, std::vector<Event>>> groupByProcessAndEvent(
    const std::vector<Event>& events) {

    // std::map será usado. Por padrão, ele usa um Red-Black Tree, garantindo a ordenação
    // das chaves (processName e eventCode) automaticamente.
    std::map<std::string, std::map<int, std::vector<Event>>> grouped;

    for (const auto& event : events) {
        // Insere o evento na sua posição hierárquica
        grouped[event.processName][event.eventCode].push_back(event);
    }
    return grouped;
}

/**
 * Sanitiza o nome do processo para uso seguro em nomes de arquivo.
 */
std::string sanitizeProcessName(const std::string& name) {
    std::string safeName = name;
    // Substitui quaisquer caracteres que não sejam alfanuméricos, ponto ou hífen por '_'
    for (char& c : safeName) {
        if (!std::isalnum(c) && c != '.' && c != '-') {
            c = ' ';
        }
    }
    return safeName;
}

/**
 * Escreve um arquivo de resumo para cada processo.
 */
void writeOutputFiles(
    const std::map<std::string, std::map<int, std::vector<Event>>>& grouped,
    const std::string& basePath) {

    const std::string OUTPUT_HEADER = "EVENT|UID|PID|PROCESS_NAME|COUNTER|FIRST_TIMESTAMP";

    // Cria o diretório base se não existir (STL filesystem)
    fs::create_directories(basePath);

    for (const auto& processEntry : grouped) {
        const std::string& processName = processEntry.first;
        const auto& eventMap = processEntry.second;

        std::string safeName = sanitizeProcessName(processName);
        fs::path outputPath = fs::path(basePath) / (safeName + ".txt");

        std::ofstream outputFile(outputPath);

        if (!outputFile.is_open()) {
            std::cerr << "ERRO: Não foi possível criar o arquivo de saída: " << outputPath << std::endl;
            continue;
        }

        outputFile << OUTPUT_HEADER << "\n";

        for (const auto& eventEntry : eventMap) {
            int eventCode = eventEntry.first;
            std::vector<Event> eventList = eventEntry.second;

            // 1. Ordena a lista de eventos pelo timestamp
            // std::sort da STL
            std::sort(eventList.begin(), eventList.end(),
                      [](const Event& a, const Event& b) {
                          return a.timestamp < b.timestamp;
                      });

            // 2. Calcula o resumo
            int counter = eventList.size();
            // O primeiro evento após a ordenação é o mais antigo
            const Event& firstEvent = eventList.front();
            long long firstTimestamp = firstEvent.timestamp;

            // 3. Escreve a linha de resumo (Formatação C++)
            outputFile << eventCode << "|"
                       << firstEvent.userId << "|"
                       << firstEvent.processId << "|"
                       << firstEvent.processName << "|"
                       << counter << "|"
                       << firstTimestamp << "\n";
        }
        outputFile.close();
    }
}

// ---------------------------------------------------------------------
// 3. FUNÇÃO PRINCIPAL (MAIN)
// ---------------------------------------------------------------------
int main() {
    // Configurações
    const std::string BASE_PATH = "C:\\Users\\Samsung\\Desktop\\Sidi";
    const std::string INPUT_FILENAME = "teste.txt";
    std::string fullInputPath = BASE_PATH + "\\" + INPUT_FILENAME;

    std::cout << "Iniciando processamento do arquivo: " << fullInputPath << std::endl;

    // 1. Leitura
    std::vector<Event> events = readEvents(fullInputPath);

    if (events.empty()) {
        std::cout << "Processamento encerrado. Nenhum evento válido lido." << std::endl;
        return 1;
    }

    std::cout << "Total de eventos lidos: " << events.size() << std::endl;

    // 2. Agrupamento (Lógica de Negócio)
    auto grouped = groupByProcessAndEvent(events);

    std::cout << "Total de processos únicos: " << grouped.size() << std::endl;

    // 3. Escrita
    writeOutputFiles(grouped, BASE_PATH);

    std::cout << "Arquivos de resumo gerados com sucesso na pasta: " << BASE_PATH << std::endl;

    return 0;
}