// задание 2 Прогресс-бар.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//

#include <iostream>
#include <iomanip>
#include <thread>
#include <vector>
#include <chrono>
#include <mutex>
#include <barrier>
#include <windows.h> // Для консольных функций Windows

// Ваш класс для управления консолью
class consol_parameter
{
public:
    static void SetColor(int text, int background)
    {
        SetConsoleTextAttribute(hStdOut, (WORD)((background << 4) | text));
    }
    static void SetPosition(int x, int y)
    {
        COORD point;
        point.X = x;
        point.Y = y;
        SetConsoleCursorPosition(hStdOut, point);
    }
private:
    static HANDLE hStdOut;
};
HANDLE consol_parameter::hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);

// Класс для инкапсуляции одного прогресс-бара
class ProgressBar {
private:
    int thread_number;
    int bar_length;
    std::chrono::high_resolution_clock::time_point start_time;
    std::thread::id thread_id;

public:
    ProgressBar(int number, int length)
        : thread_number(number), bar_length(length), start_time(std::chrono::high_resolution_clock::now()), thread_id(std::this_thread::get_id()) {
    }

    void Update(int progress) {
        // Вычисляем позицию (всегда с начала строки X=0)
        consol_parameter::SetPosition(0, thread_number - 1);

        // Вычисляем процент выполнения
        float percent = static_cast<float>(progress) / bar_length * 100;

        // Задаем цвет в зависимости от прогресса
        if (percent < 33) {
            consol_parameter::SetColor(12, 0); // Красный текст
        }
        else if (percent < 66) {
            consol_parameter::SetColor(14, 0); // Желтый текст
        }
        else {
            consol_parameter::SetColor(10, 0); // Зеленый текст
        }

        // Выводим информацию о потоке
        std::cout << "Thread #" << std::setw(2) << thread_number
            << " (ID: " << thread_id << "): [";

        // Выводим сам индикатор
        for (int i = 0; i < bar_length; ++i) {
            if (i < progress) {
                std::cout << "#";
            }
            else {
                std::cout << " ";
            }
        }

        // Выводим процент и сбрасываем цвет на стандартный (белый)
        consol_parameter::SetColor(15, 0);
        std::cout << "] " << std::fixed << std::setprecision(1) << percent << "%\r" << std::flush;
    }

    void Finish() {
        // Вычисляем позицию для финального сообщения
        consol_parameter::SetPosition(0, thread_number - 1);

        // Вычисляем общее время работы потока в миллисекундах
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

        // Выводим финальную строку с результатом на новой строке (\n)
        std::cout << "Thread #" << std::setw(2) << thread_number
            << " completed in " << duration_ms << " ms" << std::endl;
    }
};

// Глобальный мьютекс для синхронизации вывода в консоль
std::mutex console_mtx;

// Функция, выполняемая в каждом потоке
void calculation_task(int thread_number, int bar_length, std::barrier<>& start_barrier) {
    // Ждем всех перед стартом
    start_barrier.arrive_and_wait();

    ProgressBar bar(thread_number, bar_length);

    for (int i = 0; i <= bar_length; ++i) { // <= чтобы показать 100% в конце
        // Имитация полезной работы
        std::this_thread::sleep_for(std::chrono::milliseconds(50));

        // Блокируем мьютекс для безопасного вызова Update()
        {
            std::lock_guard<std::mutex> lock(console_mtx);
            bar.Update(i);
        }
    }

    // Блокируем мьютекс для финального вывода
    {
        std::lock_guard<std::mutex> lock(console_mtx);
        bar.Finish();
    }
}

int main() {
    const int num_threads = 4;
    const int bar_length = 30;

    // Создаем барьер для num_threads + 1 участников (включая main)
    std::barrier<> start_barrier(num_threads + 1);

    std::vector<std::thread> threads;

    // Запускаем потоки
    for (int i = 0; i < num_threads; ++i) {
        threads.emplace_back(calculation_task, i + 1, bar_length, std::ref(start_barrier));
    }

    // Главный поток также ждет у барьера
    start_barrier.arrive_and_wait();

    // Ожидаем завершения всех потоков
    for (auto& t : threads) {
        t.join();
    }

    return 0;
}

// Запуск программы: CTRL+F5 или меню "Отладка" > "Запуск без отладки"
// Отладка программы: F5 или меню "Отладка" > "Запустить отладку"

// Советы по началу работы 
//   1. В окне обозревателя решений можно добавлять файлы и управлять ими.
//   2. В окне Team Explorer можно подключиться к системе управления версиями.
//   3. В окне "Выходные данные" можно просматривать выходные данные сборки и другие сообщения.
//   4. В окне "Список ошибок" можно просматривать ошибки.
//   5. Последовательно выберите пункты меню "Проект" > "Добавить новый элемент", чтобы создать файлы кода, или "Проект" > "Добавить существующий элемент", чтобы добавить в проект существующие файлы кода.
//   6. Чтобы снова открыть этот проект позже, выберите пункты меню "Файл" > "Открыть" > "Проект" и выберите SLN-файл.
