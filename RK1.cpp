#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <vector>

// клас конвейер обработки
class Conveyor {
private:
    std::mutex mtx;                          // мютекс для защиты общего ресурса
    std::condition_variable cv;              // условная переменная для ожидания
    std::atomic<int> currentStage;           // атомарный текущий этап
    int totalStages;                         // этапов всего
    
public:
    Conveyor(int stages) : totalStages(stages), currentStage(0) {}
    
    // метода для этапа обработки
    void processStage(int stageId, const std::string& stageName) {
        std::unique_lock<std::mutex> lock(mtx);
        
        // жждем очередь
        cv.wait(lock, [this, stageId]() {
            return currentStage.load() == stageId;
        });
        
        // обработка
        std::cout << "Этап " << stageId << " (" << stageName << ") начал обработку" << std::endl;
        
        // симуляция работы
        std::this_thread::sleep_for(std::chrono::milliseconds(500 + stageId * 100));
        
        std::cout << "Этап " << stageId << " (" << stageName << ") завершил обработку" << std::endl;
        
        // некст этап
        currentStage.fetch_add(1);
        
        // говорим об этом потокам
        cv.notify_all();
    }
    
    // проверяем готовность
    bool isCompleted() const {
        return currentStage.load() >= totalStages;
    }
    
    // получаем текущий этап
    int getCurrentStage() const {
        return currentStage.load();
    }
};

// фция для первого этапа
void stage1(Conveyor& conveyor) {
    conveyor.processStage(0, "Подготовка товара");
}

// фция для второго этапа
void stage2(Conveyor& conveyor) {
    conveyor.processStage(1, "Сборка компонентов");
}

// фция для третьего этапа
void stage3(Conveyor& conveyor) {
    conveyor.processStage(2, "Контроль качества");
}

// фция для четвертого этапа
void stage4(Conveyor& conveyor) {
    conveyor.processStage(3, "Упаковка и отгрузка");
}

int main() {
    std::cout << "=== Запуск производственного конвейера ===" << std::endl;
    std::cout << "Всего этапов: 4" << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    
    // конвейер с 4 этапами
    Conveyor conveyor(4);
    
    // запускаем все 4 потока одновременно
    std::thread t1(stage1, std::ref(conveyor));
    std::thread t2(stage2, std::ref(conveyor));
    std::thread t3(stage3, std::ref(conveyor));
    std::thread t4(stage4, std::ref(conveyor));
    
    // мониторинг процесса
    std::thread monitor([&conveyor]() {
        while (!conveyor.isCompleted()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            int current = conveyor.getCurrentStage();
            if (current < 4) {
                std::cout << "[Монитор] Текущий этап: " << current << std::endl;
            }
        }
        std::cout << "[Монитор] Все этапы завершены!" << std::endl;
    });
    
    // оожидаем завершения всех потоков
    t1.join();
    t2.join();
    t3.join();
    t4.join();
    monitor.join();
    
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "=== Работа конвейера завершена ===" << std::endl;
    
    return 0;
}