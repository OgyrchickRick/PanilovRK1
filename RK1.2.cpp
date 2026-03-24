#include <iostream>
#include <thread>
#include <vector>
#include <queue>
#include <random>
#include <chrono>
#include <semaphore>
#include <mutex>
#include <iomanip>

// класс для вида задачи
class Task {
private:
    int id;
    int queueId;
    int processingTime;
    
public:
    Task(int id, int queueId, int processingTime) 
        : id(id), queueId(queueId), processingTime(processingTime) {}
    
    int getId() const { return id; }
    int getQueueId() const { return queueId; }
    int getProcessingTime() const { return processingTime; }
    
    void process() {
        std::this_thread::sleep_for(std::chrono::milliseconds(processingTime));
    }
    
    void print() const {
        std::cout << "Задача #" << id << " (очередь " << queueId 
                  << ", время: " << processingTime << "ms)";
    }
};

// класс для очередей
class TaskQueue {
private:
    std::queue<Task> tasks;
    std::mutex mtx;
    std::counting_semaphore<> semaphore;
    
public:
    TaskQueue(int maxConcurrent) : semaphore(maxConcurrent) {}
    
    void addTask(const Task& task) {
        std::lock_guard<std::mutex> lock(mtx);
        tasks.push(task);
        std::cout << "[Добавлено] ";
        task.print();
        std::cout << " добавлена в очередь" << std::endl;
    }
    
    // берем задачу из очереди
    bool getTask(Task& task) {
        semaphore.acquire(); 
        
        std::lock_guard<std::mutex> lock(mtx);
        if (tasks.empty()) {
            semaphore.release(); 
            return false;
        }
        
        task = tasks.front();
        tasks.pop();
        return true;
    }
    
    // заканчиваем обработку
    void finishTask() {
        semaphore.release();  // оосвобождаем семафор
    }
    
    // проверка пустой очереди
    bool isEmpty() {
        std::lock_guard<std::mutex> lock(mtx);
        return tasks.empty();
    }
    
    // проверка размера
    size_t size() {
        std::lock_guard<std::mutex> lock(mtx);
        return tasks.size();
    }
};

class QueueManager {
private:
    TaskQueue queue1;
    TaskQueue queue2;
    std::mutex printMutex;
    
public:
    QueueManager() : queue1(2), queue2(2) {} 
    
    void addTask(int queueId, int taskId, int processingTime) {
        Task task(taskId, queueId, processingTime);
        if (queueId == 1) {
            queue1.addTask(task);
        } else {
            queue2.addTask(task);
        }
    }
    
   
    bool getTask(Task& task, int workerId) {
        if (queue1.getTask(task)) {
            logWorkerAction(workerId, "взял задачу из очереди 1", task);
            return true;
        }
        
        if (queue2.getTask(task)) {
            logWorkerAction(workerId, "взял задачу из очереди 2", task);
            return true;
        }
        
        return false;
    }
    
    void finishTask(const Task& task) {
        if (task.getQueueId() == 1) {
            queue1.finishTask();
            logTaskCompletion(task);
        } else {
            queue2.finishTask();
            logTaskCompletion(task);
        }
    }
    
    void printStatus() {
        std::lock_guard<std::mutex> lock(printMutex);
        std::cout << "\nТЕКУЩИЙ СТАТУС ОЧЕРЕДЕЙ " << std::endl;
        std::cout << "Очередь 1: " << queue1.size() << " задач" << std::endl;
        std::cout << "Очередь 2: " << queue2.size() << " задач" << std::endl;
    }
    
private:
    void logWorkerAction(int workerId, const std::string& action, const Task& task) {
        std::lock_guard<std::mutex> lock(printMutex);
        std::cout << "[Рабочий " << workerId << "] " << action << ": ";
        task.print();
        std::cout << std::endl;
    }
    
    void logTaskCompletion(const Task& task) {
        std::lock_guard<std::mutex> lock(printMutex);
        std::cout << "[Завершено] ";
        task.print();
        std::cout << " выполнена" << std::endl;
    }
};

// класс рабочего
class Worker {
private:
    int id;
    QueueManager& queueManager;
    std::atomic<bool>& active;
    std::atomic<int>& processedCount;
    std::mt19937 rng;
    
public:
    Worker(int id, QueueManager& qm, std::atomic<bool>& act, std::atomic<int>& count)
        : id(id), queueManager(qm), active(act), processedCount(count), rng(std::random_device{}()) {}
    
    void run() {
        std::uniform_int_distribution<> dist(100, 500);  
        
        while (active.load()) {
            Task task(0, 0, 0);
            
            if (queueManager.getTask(task, id)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(task.getProcessingTime()));
                
                queueManager.finishTask(task);
                processedCount++;
                
                std::this_thread::sleep_for(std::chrono::milliseconds(dist(rng) / 10));
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
        
        std::cout << "[Рабочий " << id << "] завершил работу. Обработано задач: " 
                  << processedCount.load() << std::endl;
    }
};

void generateTasks(QueueManager& queueManager, std::atomic<bool>& active, int totalTasks) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<> queueDist(1, 2);
    std::uniform_int_distribution<> timeDist(200, 800);
    
    for (int i = 1; i <= totalTasks && active.load(); ++i) {
        int queueId = queueDist(rng);
        int processingTime = timeDist(rng);
        
        queueManager.addTask(queueId, i, processingTime);
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100 + rng() % 200));
    }
    
    std::cout << "\n ВСЕ ЗАДАЧИ ДОБАВЛЕНЫ " << std::endl;
}

int main() {
    std::cout << "║     СИСТЕМА ОБРАБОТКИ ЗАДАЧ С ДВУМЯ ОЧЕРЕДЯМИ      ║" << std::endl;
    std::cout << "Рабочих: 5 | Очередей: 2 | Каждая очередь: 2 слота" << std::endl;
    
    QueueManager queueManager;
    std::atomic<bool> active(true);
    std::atomic<int> totalProcessed(0);
    
    std::vector<std::thread> workers;
    for (int i = 1; i <= 5; ++i) {
        workers.emplace_back([i, &queueManager, &active, &totalProcessed]() {
            Worker worker(i, queueManager, active, totalProcessed);
            worker.run();
        });
    }
    
    std::thread generator(generateTasks, std::ref(queueManager), std::ref(active), 20);
    
    std::thread monitor([&queueManager, &totalProcessed, &active]() {
        int lastProcessed = 0;
        int idleCount = 0;
        
        while (active.load()) {
            std::this_thread::sleep_for(std::chrono::seconds(2));
            
            if (totalProcessed.load() > lastProcessed) {
                queueManager.printStatus();
                std::cout << "Всего обработано задач: " << totalProcessed.load() << std::endl;
                lastProcessed = totalProcessed.load();
                idleCount = 0;
            } else {
                idleCount++;
                if (idleCount >= 5) {  // 10 секунд без прогресса
                    std::cout << "\n[Монитор] Нет активности в течение 10 секунд. Завершаем работу..." << std::endl;
                    active.store(false);
                }
            }
        }
    });
    
    generator.join();
    
    std::this_thread::sleep_for(std::chrono::seconds(3));
    
    active.store(false);
    
    for (auto& worker : workers) {
        worker.join();
    }
    
    monitor.join();
    
    std::cout << " ИТОГОВАЯ СТАТИСТИКА " << std::endl;
    std::cout << "Всего обработано задач: " << totalProcessed.load() << std::endl;
    std::cout << "Работа системы завершена" << std::endl;
    
    return 0;
}