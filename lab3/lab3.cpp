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
template <typename T>
void swap_values(T& left, T& right, size_t& copy_counter) {
    T buffer(move(left));
    left = move(right);
    right = move(buffer);
    copy_counter += 3;
}

// Одно сравнение с подсчётом
template <typename T>
bool is_less(const T& left, const T& right, size_t& comparison_counter) {
    comparison_counter++;
    return left < right;
}

// Отсортирован от меньшего к большему
template <typename T>
bool is_sorted_by_less(const vector<T>& data) {
    for (size_t index = 1; index < data.size(); index++) {
        if (data[index] < data[index - 1]) {
            return false;
        }
    }

    return true;
}

// Двусвязный список, на котором работает пузырьковая сортировка
template <typename T>
class LinkedList {
public:
    struct Node {
        T value;
        Node* prev;
        Node* next;

        Node(T&& item, Node* prev_node, Node* next_node)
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

    void push_back(T&& value) {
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
template <typename T>
stats bubble_sort(vector<T>& data) {
    stats result;
    LinkedList<T> list;
    for (size_t index = 0; index < data.size(); index++) {
        list.push_back(move(data[index]));
    }

    size_t pass_length = list.size();
    bool swapped = true;
    while (swapped && pass_length > 1) {
        swapped = false;
        typename LinkedList<T>::Node* current = list.head();
        for (size_t index = 0; index + 1 < pass_length; index++) {
            if (is_less(current->next->value, current->value, result.comparison_count)) {
                swap_values(current->value, current->next->value, result.copy_count);
                swapped = true;
            }

            current = current->next;
        }

        pass_length--;
    }

    typename LinkedList<T>::Node* current = list.head();
    for (size_t index = 0; index < data.size(); index++) {
        data[index] = move(current->value);
        current = current->next;
    }

    return result;
}

// Сортировка расчёской
template <typename T>
stats comb_sort(vector<T>& data) {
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
template <typename T>
void sift_down(vector<T>& data, size_t root, size_t limit, stats& result) {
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
template <typename T>
stats heap_sort(vector<T>& data) {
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
const size_t TrialCount = 100;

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
            if (!is_sorted_by_less(values)) {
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
        if (!is_sorted_by_less(sorted_values)) {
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
        if (!is_sorted_by_less(reversed_values)) {
            throw runtime_error("В обратном порядке получился несортированный массив");
        }

        append_result(output, sort_name, length, "обратный",
            static_cast<double>(reversed_result.comparison_count),
            static_cast<double>(reversed_result.copy_count));
        cout << "  " << sort_name << ", длина " << length << ": готово" << endl;
    }
}

// ------------------------- Демонстрация -------------------------
// Тестовый класс: параметры A и B Сравнение по параметру A, при равенстве - по параметру B
class ParametersAB {
public:
    ParametersAB()
        : _parameters_a(0), _parameters_b(0) {
    }

    ParametersAB(int parameters_a, int parameters_b)
        : _parameters_a(parameters_a), _parameters_b(parameters_b) {
    }

    bool operator<(const ParametersAB& other) const {
        if (_parameters_a != other._parameters_a) {
            return _parameters_a < other._parameters_a;
        }

        return _parameters_b < other._parameters_b;
    }

    int parameters_a() const {
        return _parameters_a;
    }

    int parameters_b() const {
        return _parameters_b;
    }

private:
    int _parameters_a;
    int _parameters_b;
};

ostream& operator<<(ostream& stream, const ParametersAB& value) {
    return stream << "(A=" << value.parameters_a() << ", B=" << value.parameters_b() << ')';
}

vector<string> random_words(size_t count, mt19937& generator) {
    static const string alphabet = "abcdefghijklmnopqrstuvwxyz";
    uniform_int_distribution<size_t> length_distribution(3, 9);
    uniform_int_distribution<size_t> letter_distribution(0, alphabet.size() - 1);
    vector<string> words;
    words.reserve(count);
    for (size_t index = 0; index < count; index++) {
        string word;
        const size_t word_length = length_distribution(generator);
        for (size_t letter_index = 0; letter_index < word_length; letter_index++) {
            word.push_back(alphabet[letter_distribution(generator)]);
        }

        words.push_back(word);
    }

    return words;
}

vector<ParametersAB> random_parameter_ab(size_t count, mt19937& generator) {
    uniform_int_distribution<int> parameter_a_distribution(0, 999);
    uniform_int_distribution<int> parameter_b_distribution(0, 99);
    vector<ParametersAB> parameter_ab;
    parameter_ab.reserve(count);
    for (size_t index = 0; index < count; index++) {
        parameter_ab.emplace_back(parameter_a_distribution(generator), parameter_b_distribution(generator));
    }

    return parameter_ab;
}

template <typename T>
void show_head(const vector<T>& data, size_t count) {
    for (size_t index = 0; index < count && index < data.size(); index++) {
        cout << data[index] << ' ';
    }

    cout << endl;
}

void demo_on_strings(mt19937& generator) {
    const vector<string> words = random_words(10, generator);
    cout << "Строка до: ";
    show_head(words, 10);

    vector<string> buffer = words;
    const stats bubble_result = bubble_sort(buffer);
    if (!is_sorted_by_less(buffer)) {
        throw runtime_error("Не удалось выполнить пузырьковую сортировку строк");
    }

    cout << "Пузырьковая сортировка  : сравнения=" << bubble_result.comparison_count
        << " копирования=" << bubble_result.copy_count << " | ";
    show_head(buffer, 10);

    buffer = words;
    const stats comb_result = comb_sort(buffer);
    if (!is_sorted_by_less(buffer)) {
        throw runtime_error("Не удалось выполнить сортировку расчёской строк");
    }

    cout << "Сортировка расчёской    : сравнения=" << comb_result.comparison_count
        << " копирования=" << comb_result.copy_count << " | ";
    show_head(buffer, 10);

    buffer = words;
    const stats heap_result = heap_sort(buffer);
    if (!is_sorted_by_less(buffer)) {
        throw runtime_error("Не удалось выполнить пирамидальную сортировку строк");
    }

    cout << "Пирамидальная сортировка: сравнения=" << heap_result.comparison_count
        << " копирования=" << heap_result.copy_count << " | ";
    show_head(buffer, 10);
}

void demo_on_parameter_ab(mt19937& generator) {
    const vector<ParametersAB> parameter_ab = random_parameter_ab(10, generator);
    cout << endl << "Параметры A и B до: ";
    show_head(parameter_ab, 10);

    vector<ParametersAB> buffer = parameter_ab;
    const stats bubble_result = bubble_sort(buffer);
    if (!is_sorted_by_less(buffer)) {
        throw runtime_error("Ошибка пузырьковой сортировки по параметрам A и B");
    }

    cout << "Пузырьковая сортировка:   сравнения=" << bubble_result.comparison_count
        << " копирования=" << bubble_result.copy_count << " | ";
    show_head(buffer, 10);

    buffer = parameter_ab;
    const stats comb_result = comb_sort(buffer);
    if (!is_sorted_by_less(buffer)) {
        throw runtime_error("Ошибка сортировки расчёской по параметрам A и B");
    }

    cout << "Сортировка расчёской:     сравнения=" << comb_result.comparison_count
        << " копирования=" << comb_result.copy_count << " | ";
    show_head(buffer, 10);

    buffer = parameter_ab;
    const stats heap_result = heap_sort(buffer);
    if (!is_sorted_by_less(buffer)) {
        throw runtime_error("Ошибка пирамидальной сортировки по параметрам A и B");
    }

    cout << "Пирамидальная сортировка: сравнения=" << heap_result.comparison_count
        << " копирования=" << heap_result.copy_count << " | ";
    show_head(buffer, 10);
}

void run_demo() {
    mt19937 generator(Seed + 1);
    demo_on_strings(generator);
    demo_on_parameter_ab(generator);
}

int main(int argc, char* argv[]) {
    try {
        string mode = "all";
        size_t trial_count = TrialCount;
        string sort_filter;
        size_t max_length = 50000;
        size_t min_length = 0;
        if (argc > 1) {
            mode = argv[1];
        }

        if (argc > 2) {
            trial_count = static_cast<size_t>(stoull(argv[2]));
            if (trial_count == 0) {
                throw runtime_error("Количество прогонов должно быть больше нуля");
            }
        }

        if (argc > 3) {
            sort_filter = argv[3];
        }

        if (argc > 4) {
            max_length = static_cast<size_t>(stoull(argv[4]));
        }

        if (argc > 5) {
            min_length = static_cast<size_t>(stoull(argv[5]));
        }

        if (mode == "bench" || mode == "all") {
            ofstream output("sorting_results.csv");
            if (!output.is_open()) {
                throw runtime_error("Не удается открыть файл sorting_results.csv для записи");
            }

            output << "\xEF\xBB\xBF" << "сортировка,длина,тип,количество сравнений,количество копирований" << endl;

            const struct {
                const char* name;
                stats(*function)(vector<int>&);
            } Sorts[] = {
                { "bubble", &bubble_sort<int> },
                { "comb", &comb_sort<int> },
                { "heap", &heap_sort<int> },
            };
            for (const auto& entry : Sorts) {
                if (!sort_filter.empty() && sort_filter != entry.name) {
                    continue;
                }

                cout << "Измерение " << entry.name << "..." << endl;
                measure_sort(entry.name, entry.function, trial_count, max_length, min_length, output);
            }

            cout << "Результаты сохранены в файле sorting_results.csv" << endl;
        }

        if (mode == "demo" || mode == "all") {
            run_demo();
        }
    }
    catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << endl;
        return 1;
    }

    return 0;
}
