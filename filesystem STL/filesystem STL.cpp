#include <iostream>
#include <thread>
#include <mutex>
#include <fstream>
#include <vector>
#include <chrono>
#include <random>
#include <filesystem>
#include <iomanip>
#include <queue>
#include <condition_variable>
#include <numeric>

using namespace std;
namespace fs = filesystem;

mutex mtx;
mutex logMtx;
const int MAX_LOG_SIZE = 1024 * 10;

class Race {
private:
    int threadId;
    int distance;
    int position;

public:
    Race(int id) : threadId(id), distance(0), position(0) {}

    void write(const string& message) {
        mtx.lock();
        ofstream file("race_" + to_string(threadId) + ".txt", ios::app);
        if (file.is_open()) {
            file << message << endl;
        }
        file.close();
        mtx.unlock();
    }

    void read() {
        mtx.lock();
        ifstream file("race_" + to_string(threadId) + ".txt");
        if (file.is_open()) {
            string line;
            cout << "\n=== Результаты потока " << threadId << " ===" << endl;
            while (getline(file, line)) {
                cout << line << endl;
            }
            file.close();
        }
        mtx.unlock();
    }

    void logToFile(const string& message) {
        logMtx.lock();

        ifstream checkLog("log.txt", ios::binary);
        if (checkLog.is_open()) {
            checkLog.seekg(0, ios::end);
            int size = checkLog.tellg();
            checkLog.close();

            if (size > MAX_LOG_SIZE) {
                ofstream clearLog("log.txt", ios::trunc);
                clearLog.close();
            }
        }

        ofstream logFile("log.txt", ios::app);
        if (logFile.is_open()) {
            auto now = chrono::system_clock::now();
            time_t time = chrono::system_clock::to_time_t(now);
            logFile << put_time(localtime(&time), "%H:%M:%S") << " | " << message << endl;
        }
        logFile.close();
        logMtx.unlock();
    }

    void action() {
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dist(1, 5);

        while (distance < 100) {
            int step = dist(gen);
            distance += step;
            position++;

            string msg = "Поток " + to_string(threadId) +
                " | Шаг " + to_string(position) +
                " | Пройдено: " + to_string(distance) + "м";

            write(msg);
            logToFile(msg);

            cout << msg << endl;

            this_thread::sleep_for(chrono::milliseconds(100 + dist(gen) * 20));
        }

        string finishMsg = "Поток " + to_string(threadId) + " ФИНИШИРОВАЛ! Время: " +
            to_string(position) + " шагов";
        write(finishMsg);
        logToFile(finishMsg);
        cout << "\n" << finishMsg << endl;
    }

    void run() {
        if (!fs::exists("logs")) {
            fs::create_directory("logs");
        }

        action();
        read();
    }
};

void task1() {
    system("cls");
    cout << "=== ГОНКА ПОТОКОВ ===" << endl;
    cout << "Дистанция: 100 метров" << endl << endl;

    vector<thread> threads;
    vector<Race> racers;

    for (int i = 1; i <= 5; i++) {
        racers.push_back(Race(i));
    }

    for (int i = 0; i < 5; i++) {
        threads.push_back(thread(&Race::run, &racers[i]));
    }

    for (auto& t : threads) {
        t.join();
    }

    cout << "\n=== ВСЕ ПОТОКИ ФИНИШИРОВАЛИ ===" << endl;
}

void sumPart(const vector<int>& arr, int start, int end, long long& result, mutex& mtx) {
    long long partialSum = 0;
    for (int i = start; i < end; i++) {
        partialSum += arr[i];
    }

    lock_guard<mutex> lock(mtx);
    result += partialSum;
}

void task2() {
    system("cls");
    cout << "=== ПОДСЧЕТ СУММЫ МАССИВА ===" << endl;

    const int SIZE = 10000000;
    const int NUM_THREADS = 4;

    vector<int> arr(SIZE);
    for (int i = 0; i < SIZE; i++) {
        arr[i] = i + 1;
    }

    auto start = chrono::high_resolution_clock::now();

    vector<thread> threads;
    long long totalSum = 0;
    mutex mtx;

    int partSize = SIZE / NUM_THREADS;
    for (int i = 0; i < NUM_THREADS; i++) {
        int startIdx = i * partSize;
        int endIdx = (i == NUM_THREADS - 1) ? SIZE : (i + 1) * partSize;
        threads.push_back(thread(sumPart, ref(arr), startIdx, endIdx, ref(totalSum), ref(mtx)));
    }

    for (auto& t : threads) {
        t.join();
    }

    auto end = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

    cout << "Сумма элементов: " << totalSum << endl;
    cout << "Время выполнения: " << duration.count() << " мс" << endl;

    long long checkSum = (long long)SIZE * (SIZE + 1) / 2;
    cout << "Проверка: " << checkSum << endl;
}

struct Pixel {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};

class ImageProcessor {
private:
    vector<Pixel> pixels;
    int width, height;
    mutex mtx;

public:
    ImageProcessor(const string& filename) {
        ifstream file(filename, ios::binary);
        if (!file) {
            cerr << "Не удалось открыть файл" << endl;
            return;
        }

        file.seekg(0, ios::end);
        int size = file.tellg();
        file.seekg(0, ios::beg);

        vector<char> buffer(size);
        file.read(buffer.data(), size);
        file.close();

        width = 800;
        height = 600;
        pixels.resize(width * height);

        for (int i = 0; i < width * height && i < size / 3; i++) {
            pixels[i].red = buffer[i * 3];
            pixels[i].green = buffer[i * 3 + 1];
            pixels[i].blue = buffer[i * 3 + 2];
        }
    }

    void applyGrayscale(int startRow, int endRow) {
        for (int i = startRow; i < endRow; i++) {
            for (int j = 0; j < width; j++) {
                int idx = i * width + j;
                unsigned char gray = pixels[idx].red * 0.3 +
                    pixels[idx].green * 0.59 +
                    pixels[idx].blue * 0.11;
                pixels[idx].red = gray;
                pixels[idx].green = gray;
                pixels[idx].blue = gray;
            }
        }
    }

    void applySepia(int startRow, int endRow) {
        for (int i = startRow; i < endRow; i++) {
            for (int j = 0; j < width; j++) {
                int idx = i * width + j;
                unsigned char r = pixels[idx].red;
                unsigned char g = pixels[idx].green;
                unsigned char b = pixels[idx].blue;

                pixels[idx].red = min(255, (int)(r * 0.393 + g * 0.769 + b * 0.189));
                pixels[idx].green = min(255, (int)(r * 0.349 + g * 0.686 + b * 0.168));
                pixels[idx].blue = min(255, (int)(r * 0.272 + g * 0.534 + b * 0.131));
            }
        }
    }

    void processWithThreads(int numThreads, int filterType) {
        auto start = chrono::high_resolution_clock::now();

        vector<thread> threads;
        int rowsPerThread = height / numThreads;

        for (int i = 0; i < numThreads; i++) {
            int startRow = i * rowsPerThread;
            int endRow = (i == numThreads - 1) ? height : (i + 1) * rowsPerThread;

            if (filterType == 1) {
                threads.push_back(thread(&ImageProcessor::applyGrayscale, this, startRow, endRow));
            }
            else {
                threads.push_back(thread(&ImageProcessor::applySepia, this, startRow, endRow));
            }
        }

        for (auto& t : threads) {
            t.join();
        }

        auto end = chrono::high_resolution_clock::now();
        auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);
        cout << "Время обработки: " << duration.count() << " мс" << endl;
    }

    void save(const string& filename) {
        ofstream file(filename, ios::binary);
        if (!file) {
            cerr << "Не удалось создать файл" << endl;
            return;
        }

        for (const auto& p : pixels) {
            file.write((char*)&p.red, 1);
            file.write((char*)&p.green, 1);
            file.write((char*)&p.blue, 1);
        }
        file.close();
        cout << "Изображение сохранено в " << filename << endl;
    }
};

void task3() {
    system("cls");
    cout << "=== ОБРАБОТКА ИЗОБРАЖЕНИЙ ===" << endl;

    ImageProcessor img("input.jpg");

    cout << "Выберите фильтр:" << endl;
    cout << "1. Черно-белый" << endl;
    cout << "2. Сепия" << endl;
    int choice;
    cin >> choice;

    cout << "Количество потоков: ";
    int threads;
    cin >> threads;

    img.processWithThreads(threads, choice);

    cout << "Имя выходного файла: ";
    string output;
    cin >> output;
    img.save(output);
}

template<typename T>
class ThreadSafeQueue {
private:
    queue<T> q;
    mutex mtx;
    condition_variable cv;
    bool finished = false;

public:
    void push(T value) {
        lock_guard<mutex> lock(mtx);
        q.push(value);
        cv.notify_one();
    }

    bool pop(T& value) {
        unique_lock<mutex> lock(mtx);
        cv.wait(lock, [this] { return !q.empty() || finished; });

        if (q.empty() && finished) {
            return false;
        }

        value = q.front();
        q.pop();
        return true;
    }

    void setFinished() {
        lock_guard<mutex> lock(mtx);
        finished = true;
        cv.notify_all();
    }
};

void producer(ThreadSafeQueue<int>& queue, int id, int count) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(1, 100);

    for (int i = 0; i < count; i++) {
        int value = dist(gen);
        queue.push(value);
        cout << "Производитель " << id << " создал: " << value << endl;
        this_thread::sleep_for(chrono::milliseconds(dist(gen) % 200 + 100));
    }
}

void consumer(ThreadSafeQueue<int>& queue, int id) {
    int value;
    int processed = 0;

    while (queue.pop(value)) {
        processed++;
        cout << "Потребитель " << id << " обработал: " << value
            << " (Всего: " << processed << ")" << endl;
        this_thread::sleep_for(chrono::milliseconds(200));
    }
}

void task4() {
    system("cls");
    cout << "=== ПРОИЗВОДИТЕЛЬ-ПОТРЕБИТЕЛЬ ===" << endl;

    ThreadSafeQueue<int> queue;

    vector<thread> producers;
    vector<thread> consumers;

    int numProducers = 3;
    int numConsumers = 2;
    int itemsPerProducer = 5;

    for (int i = 0; i < numProducers; i++) {
        producers.push_back(thread(producer, ref(queue), i + 1, itemsPerProducer));
    }

    for (int i = 0; i < numConsumers; i++) {
        consumers.push_back(thread(consumer, ref(queue), i + 1));
    }

    for (auto& t : producers) {
        t.join();
    }

    queue.setFinished();

    for (auto& t : consumers) {
        t.join();
    }

    cout << "\nВсе производители завершили работу" << endl;
}

mutex resultMtx;

void searchInFile(const string& filename, const string& word, int threadId) {
    ifstream file(filename);
    if (!file.is_open()) {
        lock_guard<mutex> lock(resultMtx);
        cout << "Поток " << threadId << ": Не удалось открыть " << filename << endl;
        return;
    }

    string line;
    int lineNumber = 0;
    vector<int> foundLines;

    while (getline(file, line)) {
        lineNumber++;
        if (line.find(word) != string::npos) {
            foundLines.push_back(lineNumber);
        }
    }
    file.close();

    lock_guard<mutex> lock(resultMtx);
    if (!foundLines.empty()) {
        cout << "Поток " << threadId << " | Файл: " << filename << endl;
        cout << "  Слово '" << word << "' найдено в строках: ";
        for (int line : foundLines) {
            cout << line << " ";
        }
        cout << endl;
    }
    else {
        cout << "Поток " << threadId << " | Файл: " << filename
            << " - слово не найдено" << endl;
    }
}

void task5() {
    system("cls");
    cout << "=== ПОИСК СЛОВА В ФАЙЛАХ ===" << endl;

    string word;
    cout << "Введите слово для поиска: ";
    cin >> word;

    vector<string> files = { "file1.txt", "file2.txt", "file3.txt", "file4.txt", "file5.txt" };

    vector<thread> threads;
    for (int i = 0; i < files.size(); i++) {
        if (fs::exists(files[i])) {
            threads.push_back(thread(searchInFile, files[i], word, i + 1));
        }
        else {
            cout << "Файл " << files[i] << " не найден" << endl;
        }
    }

    for (auto& t : threads) {
        t.join();
    }

    cout << "\nПоиск завершен" << endl;
}

class Sensor {
private:
    int id;
    double temperature;
    double humidity;
    double pressure;
    bool running;

public:
    Sensor(int id) : id(id), temperature(20), humidity(50), pressure(1013), running(true) {}

    void readData() {
        random_device rd;
        mt19937 gen(rd());
        uniform_real_distribution<> tempDist(18, 28);
        uniform_real_distribution<> humidDist(30, 70);
        uniform_real_distribution<> pressDist(1000, 1025);

        temperature = tempDist(gen);
        humidity = humidDist(gen);
        pressure = pressDist(gen);
    }

    void analyzeData() {
        lock_guard<mutex> lock(logMtx);

        auto now = chrono::system_clock::now();
        time_t time = chrono::system_clock::to_time_t(now);

        cout << "Датчик " << id << " | ";
        cout << put_time(localtime(&time), "%H:%M:%S") << " | ";
        cout << "Температура: " << fixed << setprecision(1) << temperature << "°C | ";
        cout << "Влажность: " << humidity << "% | ";
        cout << "Давление: " << pressure << " гПа";

        if (temperature > 25) cout << " | ВНИМАНИЕ: Высокая температура!";
        if (humidity > 65) cout << " | ВНИМАНИЕ: Высокая влажность!";
        if (pressure < 1005) cout << " | ВНИМАНИЕ: Низкое давление!";

        cout << endl;

        ofstream log("sensor_log.txt", ios::app);
        if (log.is_open()) {
            log << "Датчик " << id << " | ";
            log << put_time(localtime(&time), "%H:%M:%S") << " | ";
            log << "T:" << temperature << " H:" << humidity << " P:" << pressure << endl;
            log.close();
        }
    }

    void process(int duration) {
        int iterations = 0;
        while (running && iterations < duration) {
            readData();
            analyzeData();
            iterations++;
            this_thread::sleep_for(chrono::seconds(2));
        }
    }

    void stop() {
        running = false;
    }
};

void task6() {
    system("cls");
    cout << "=== ОБРАБОТКА ДАННЫХ ДАТЧИКОВ ===" << endl;
    cout << "Мониторинг окружающей среды" << endl << endl;

    int numSensors = 4;
    int duration = 5;

    vector<Sensor> sensors;
    vector<thread> threads;

    for (int i = 0; i < numSensors; i++) {
        sensors.push_back(Sensor(i + 1));
    }

    cout << "Запуск " << numSensors << " датчиков..." << endl;
    cout << "Время работы: " << duration << " циклов" << endl << endl;

    for (int i = 0; i < numSensors; i++) {
        threads.push_back(thread(&Sensor::process, &sensors[i], duration));
    }

    for (auto& t : threads) {
        t.join();
    }

    cout << "\n=== МОНИТОРИНГ ЗАВЕРШЕН ===" << endl;
    cout << "Данные сохранены в sensor_log.txt" << endl;
}

int main() {
    while (true) {
        system("cls");
        cout << "========== МНОГОПОТОЧНЫЕ ЗАДАНИЯ ==========" << endl;
        cout << "1. Гонка потоков" << endl;
        cout << "2. Сумма элементов массива" << endl;
        cout << "3. Обработка изображений" << endl;
        cout << "4. Производитель-Потребитель" << endl;
        cout << "5. Поиск слова в файлах" << endl;
        cout << "6. Обработка данных датчиков" << endl;
        cout << "0. Выход" << endl;
        cout << "===========================================" << endl;
        cout << "Выберите задание: ";

        int choice;
        cin >> choice;

        switch (choice) {
        case 1: task1(); break;
        case 2: task2(); break;
        case 3: task3(); break;
        case 4: task4(); break;
        case 5: task5(); break;
        case 6: task6(); break;
        case 0:
            cout << "Программа завершена" << endl;
            return 0;
        default:
            cout << "Неверный выбор!" << endl;
        }

        cout << "\nНажмите Enter для продолжения...";
        cin.ignore();
        cin.get();
    }

    return 0;
}