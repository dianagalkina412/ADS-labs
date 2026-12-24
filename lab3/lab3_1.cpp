#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Статистика сортировки
struct stats {
    size_t comparison_count = 0;
    size_t copy_count = 0;
};

// Обмен значений: swap считается за три копирования, поэтому обмен и подсчёт делаем явно
void swap_values(int& left, int& right, size_t& copy_count) {
    int buffer = left;
    left = right;
    right = buffer;
    copy_count += 3;
}

// Одно сравнение с подсчётом
bool is_less(int left, int right, size_t& comparison_count) {
    comparison_count++;
    return left < right;
}

// Отсортирован от меньшего к большему
bool is_sorted(const vector<int>& data) {
    for (size_t i = 1; i < data.size(); i++) {
        if (data[i] < data[i - 1]) {
            return false;
        }
    }
    return true;
}

// Двусвязный список, на котором работает пузырьковая сортировка
class LinkedList {
public:
    struct Node {
        int value;
        Node* prev;
        Node* next;

        Node(int&& item, Node* prev_node, Node* next_node)
            : value(move(item)), prev(prev_node), next(next_node) {
        }
    };

    LinkedList()
        : _head(nullptr), _tail(nullptr), _size(0) {
    }

    ~LinkedList() {
        clear();
    }

    // Копирование списка не нужно, запрещаем во избежание ошибок владения
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    void push_back(int&& value) {
        Node* new_node = new Node(move(value), _tail, nullptr);
        if (_tail == nullptr) {
            _head = new_node;
        }
        else {
            _tail->next = new_node;
        }

        _tail = new_node;
        _size++;
    }

    void clear() {
        Node* current = _head;
        while (current != nullptr) {
            Node* next_node = current->next;
            delete current;
            current = next_node;
        }

        _head = nullptr;
        _tail = nullptr;
        _size = 0;
    }

    Node* head() {
        return _head;
    }

    size_t size() const {
        return _size;
    }

private:
    Node* _head;
    Node* _tail;
    size_t _size;
};

// Пузырьковая сортировка на двусвязном списке
stats bubble_sort(vector<int>& data) {
    stats result;
    LinkedList list;
    for (size_t index = 0; index < data.size(); index++) {
        list.push_back(move(data[index]));
    }

    size_t pass_length = list.size();
    bool swapped = true;
    while (swapped && pass_length > 1) {
        swapped = false;
        typename LinkedList::Node* current = list.head();
        for (size_t index = 0; index + 1 < pass_length; index++) {
            if (is_less(current->next->value, current->value, result.comparison_count)) {
                swap_values(current->value, current->next->value, result.copy_count);
                swapped = true;
            }

            current = current->next;
        }

        pass_length--;
    }

    typename LinkedList::Node* current = list.head();
    for (size_t index = 0; index < data.size(); index++) {
        data[index] = move(current->value);
        current = current->next;
    }

    return result;
}

// Сортировка расчёской
stats comb_sort(vector<int>& data) {
    stats result;
    const size_t length = data.size();
    size_t gap = length;
    bool swapped = true;
    while (gap > 1 || swapped) {
        gap = gap * 10 / 13;
        if (gap == 0) {
            gap = 1;
        }

        swapped = false;
        for (size_t index = 0; index + gap < length; index++) {
            if (is_less(data[index + gap], data[index], result.comparison_count)) {
                swap_values(data[index], data[index + gap], result.copy_count);
                swapped = true;
            }
        }
    }

    return result;
}

// Просеивание вниз в куче на отрезке [0, limit)
void sift_down(vector<int>& data, size_t root, size_t limit, stats& result) {
    while (true) {
        size_t child = 2 * root + 1;
        if (child >= limit) {
            return;
        }

        size_t larger_child = child;
        if (child + 1 < limit) {
            if (is_less(data[child], data[child + 1], result.comparison_count)) {
                larger_child = child + 1;
            }
        }

        if (!is_less(data[root], data[larger_child], result.comparison_count)) {
            return;
        }

        swap_values(data[root], data[larger_child], result.copy_count);
        root = larger_child;
    }
}

// Пирамидальная сортировка
stats heap_sort(vector<int>& data) {
    stats result;
    const size_t length = data.size();
    if (length < 2) {
        return result;
    }

    for (size_t index = length / 2; index > 0; index--) {
        sift_down(data, index - 1, length, result);
    }

    for (size_t end = length - 1; end > 0; end--) {
        swap_values(data[0], data[end], result.copy_count);
        sift_down(data, 0, end, result);
    }

    return result;
}

// ------------------------- Эксперимент -------------------------
const uint32_t Seed = 20260101;
const size_t Sizes[] = { 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 25000, 50000 };
const size_t SizeCount = sizeof(Sizes) / sizeof(Sizes[0]);
const size_t TrialCount = 1;

vector<int> random_array(size_t length, mt19937& generator) {
    uniform_int_distribution<int> distribution(-100000, 100000);
    vector<int> values(length);
    for (size_t index = 0; index < length; index++) {
        values[index] = distribution(generator);
    }

    return values;
}

void append_result(ofstream& output, const string& sort_name, size_t length, const string& case_name, double comparison_count, double copy_count) {
    output << sort_name << ',' << length << ',' << case_name << ',' <<
        fixed << setprecision(2) << comparison_count << ',' << copy_count << endl;
}

void measure_sort(const string& sort_name, stats(*sort)(vector<int>&), size_t trial_count, size_t max_length, size_t min_length, ofstream& output) {
    mt19937 generator(Seed);
    for (size_t size_index = 0; size_index < SizeCount; size_index++) {
        const size_t length = Sizes[size_index];
        if (length > max_length || length < min_length) {
            continue;
        }

        double comparison_sum = 0.0;
        double copy_sum = 0.0;
        for (size_t trial = 0; trial < trial_count; trial++) {
            vector<int> values = random_array(length, generator);
            const stats result = sort(values);
            if (!is_sorted(values)) {
                throw runtime_error("Сортировка случайного массива привела к появлению несортированного массива");
            }

            comparison_sum += static_cast<double>(result.comparison_count);
            copy_sum += static_cast<double>(result.copy_count);
        }

        append_result(output, sort_name, length, "случайный", comparison_sum / trial_count, copy_sum / trial_count);
        vector<int> sorted_values(length);
        for (size_t index = 0; index < length; index++) {
            sorted_values[index] = static_cast<int>(index);
        }

        const stats sorted_result = sort(sorted_values);
        if (!is_sorted(sorted_values)) {
            throw runtime_error("Отсортированный случай привел к созданию несортированного массива");
        }

        append_result(output, sort_name, length, "отсортированный",
            static_cast<double>(sorted_result.comparison_count),
            static_cast<double>(sorted_result.copy_count));
        vector<int> reversed_values(length);
        for (size_t index = 0; index < length; index++) {
            reversed_values[index] = static_cast<int>(length - 1 - index);
        }

        const stats reversed_result = sort(reversed_values);
        if (!is_sorted(reversed_values)) {
            throw runtime_error("В обратном порядке получился несортированный массив");
        }

        append_result(output, sort_name, length, "обратный",
            static_cast<double>(reversed_result.comparison_count),
            static_cast<double>(reversed_result.copy_count));
        cout << "  " << sort_name << ", длина " << length << ": готово" << endl;
    }
}

int main(int argc, char* argv[]) {
    try {
        size_t trial_count = TrialCount;
        size_t max_length = 50000;
        size_t min_length = 0;
        ofstream output("sorting_results.csv");
        if (!output.is_open()) {
            throw runtime_error("Не удается открыть файл sorting_results.csv для записи");
        }

        output << "\xEF\xBB\xBF" << "сортировка,длина,тип,количество сравнений,количество копирований" << endl;

        const struct {
            const char* name;
            stats(*function)(vector<int>&);
        } Sorts[] = {
            { "bubble", &bubble_sort },
            { "comb", &comb_sort },
            { "heap", &heap_sort },
        };
        for (const auto& entry : Sorts) {
            cout << "Измерение " << entry.name << "..." << endl;
            measure_sort(entry.name, entry.function, trial_count, max_length, min_length, output);
        }

        cout << "Результаты сохранены в файле sorting_results.csv" << endl;
    }
    catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << endl;
        return 1;
    }

    return 0;
}
