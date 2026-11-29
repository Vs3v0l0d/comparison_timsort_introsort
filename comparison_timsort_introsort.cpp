#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;

int floor_log2(int n) {
    int result = 0;
    while (n > 1) {
        n /= 2;
        ++result;
    }
    return result;
}
int median_of_three(int first, int middle, int last) {
    if (first < middle) {
        if (middle < last) return middle;
        if (first < last) return last;
        return first;
    }
    if (first < last) return first;
    if (middle < last) return last;
    return middle;
}
pair<int, int> partition_range(vector<int>& a,int left, int right,int pivot) {
    int i = left;
    int j = right;
    while (i <= j) {
        while (a[i] < pivot) {
            ++i;
        }
        while (a[j] > pivot) {
            --j;
        }
        if (i <= j) {
            swap(a[i], a[j]);
            ++i;
            --j;
        }
    }
    return { j, j + 1 };
}
void insertion_sort_range(vector<int>& a, int left, int right) {
    for (int i = left + 1; i <= right; ++i) {
        int value = a[i];
        int j = i;

        while (j > left && a[j - 1] > value) {
            a[j] = a[j - 1];
            --j;
        }

        a[j] = value;
    }
}
void sift_down(vector<int>& a, int base, int root, int heap_size) {
    while (true) {
        int child = 2 * root + 1;
        if (child >= heap_size) {
            return;
        }
        if (child + 1 < heap_size &&
            a[base + child] < a[base + child + 1]) {
            ++child;
        }
        if (a[base + root] >= a[base + child]) {
            return;
        }
        swap(a[base + root], a[base + child]);
        root = child;
    }
}
void heap_sort_range(vector<int>& a, int left, int right) {
    int size = right - left + 1;

    for (int i = size / 2 - 1; i >= 0; --i) {
        sift_down(a, left, i, size);
    }
    for (int end = size - 1; end > 0; --end) {
        swap(a[left], a[left + end]);
        sift_down(a, left, 0, end);
    }
}
void introsort_part(vector<int>& a,int left,int right,int depth_limit) {
    const int INSERTION_LIMIT = 16;

    while (left < right) {
        int length = right - left + 1;
        if (length <= INSERTION_LIMIT) {
            insertion_sort_range(a, left, right);
            return;
        }
        if (depth_limit == 0) {
            heap_sort_range(a, left, right);
            return;
        }
        --depth_limit;
        int middle = left + (right - left) / 2;
        int pivot = median_of_three(a[left], a[middle], a[right]);
        pair<int, int> borders = partition_range(a, left, right, pivot);
        int end_left = borders.first;
        int begin_right = borders.second;
        int left_length = max(0, end_left - left + 1);
        int right_length = max(0, right - begin_right + 1);
        if (left_length < right_length) {
            if (left < end_left) {
                introsort_part(a, left, end_left, depth_limit);
            }
            left = begin_right;
        }
        else {
            if (begin_right < right) {
                introsort_part(a, begin_right, right, depth_limit);
            }
            right = end_left;
        }
    }
}
void introsort(vector<int>& a) {
    int n = static_cast<int>(a.size());

    if (n < 2) {
        return;
    }

    int depth_limit = 2 * floor_log2(n);
    introsort_part(a, 0, n - 1, depth_limit);
}


struct Run {
    int start;
    int length;
};
struct TimsortWorkspace {
    vector<int> buffer;
    vector<Run> runs;
    explicit TimsortWorkspace(size_t n) : buffer(n) {
        runs.reserve(n);
    }
};
int compute_min_run(int n) {
    int remainder = 0;
    while (n >= 64) {
        if (n % 2 == 1) {
            remainder = 1;
        }
        n /= 2;
    }
    return n + remainder;
}
int find_run(vector<int>& a, int start, int n) {
    if (start + 1 == n) {
        return 1;
    }
    int end = start + 2;
    if (a[start + 1] < a[start]) {
        while (end < n && a[end] < a[end - 1]) {
            ++end;
        }
        reverse(a.begin() + start, a.begin() + end);
    }
    else {
        while (end < n && a[end] >= a[end - 1]) {
            ++end;
        }
    }

    return end - start;
}
void extend_run_by_insertion(vector<int>& a,
    int start,
    int old_length,
    int target_length) {
    int end = start + target_length;
    for (int i = start + old_length; i < end; ++i) {
        int value = a[i];
        int j = i;
        while (j > start && a[j - 1] > value) {
            a[j] = a[j - 1];
            --j;
        }

        a[j] = value;
    }
}
void merge_at(vector<int>& a, TimsortWorkspace& workspace, size_t index) {
    Run left_run = workspace.runs[index];
    Run right_run = workspace.runs[index + 1];
    int left_length = left_run.length;
    for (int i = 0; i < left_length; ++i) {
        workspace.buffer[i] = a[left_run.start + i];
    }
    int i = 0;
    int j = right_run.start;
    int right_end = right_run.start + right_run.length;
    int destination = left_run.start;
    while (i < left_length && j < right_end) {
        if (a[j] < workspace.buffer[i]) {
            a[destination] = a[j];
            ++j;
        }
        else {
            a[destination] = workspace.buffer[i];
            ++i;
        }
        ++destination;
    }
    while (i < left_length) {
        a[destination] = workspace.buffer[i];
        ++i;
        ++destination;
    }
    workspace.runs[index].length += workspace.runs[index + 1].length;
    workspace.runs.erase(workspace.runs.begin() +
        static_cast<ptrdiff_t>(index + 1));
}
void collapse_stack(vector<int>& a, TimsortWorkspace& workspace) {
    vector<Run>& runs = workspace.runs;
    while (runs.size() > 1) {
        size_t n = runs.size() - 2;
        bool violation_1 = (n > 0 && runs[n - 1].length <= runs[n].length + runs[n + 1].length);
        bool violation_2 = (n > 1 && runs[n - 2].length <= runs[n - 1].length + runs[n].length);
        if (violation_1 || violation_2) {
            if (n > 0 && runs[n - 1].length < runs[n + 1].length) {
                --n;
            }
            merge_at(a, workspace, n);
        }
        else if (runs[n].length <= runs[n + 1].length) {
            merge_at(a, workspace, n);
        }
        else {
            break;
        }
    }
}
void force_merge_stack(vector<int>& a, TimsortWorkspace& workspace) {
    vector<Run>& runs = workspace.runs;
    while (runs.size() > 1) {
        size_t n = runs.size() - 2;
        if (n > 0 && runs[n - 1].length < runs[n + 1].length) {
            --n;
        }
        merge_at(a, workspace, n);
    }
}
void timsort(vector<int>& a, TimsortWorkspace& workspace) {
    int n = static_cast<int>(a.size());
    if (n < 2) {
        return;
    }
    workspace.runs.clear();
    int min_run = compute_min_run(n);
    int start = 0;

    while (start < n) {
        int run_length = find_run(a, start, n);
        int target_length = min(n - start, max(run_length, min_run));
        if (run_length < target_length) {
            extend_run_by_insertion(a, start, run_length, target_length);
            run_length = target_length;
        }
        workspace.runs.push_back({ start, run_length });
        collapse_stack(a, workspace);
        start += run_length;
    }
    force_merge_stack(a, workspace);
}

enum class DataType {
    Random,
    Sorted,
    Reversed,
    PartiallySorted
};
string data_type_name(DataType type) {
    switch (type) {
    case DataType::Random: return "random";
    case DataType::Sorted: return "sorted";
    case DataType::Reversed: return "reversed";
    case DataType::PartiallySorted: return "partially_sorted";
    }
    return "unknown";
}
vector<int> make_data(int n, DataType type, mt19937& generator) {
    vector<int> result(n);
    if (type == DataType::Sorted || type == DataType::Reversed) {
        uniform_int_distribution<int> first_dist(0, 100000);
        uniform_int_distribution<int> step_dist(1, 100);
        result[0] = first_dist(generator);
        for (int i = 1; i < n; ++i) {
            result[i] = result[i - 1] + step_dist(generator);
        }
        if (type == DataType::Reversed) {
            reverse(result.begin(), result.end());
        }
    }
    else {
        uniform_int_distribution<int> distribution(0, 1000000);
        for (int& value : result) {
            value = distribution(generator);
        }
        if (type == DataType::PartiallySorted) {
            const int BLOCK_SIZE = max(2, n / 4);
            for (int left = 0; left < n; left += BLOCK_SIZE) {
                int right = min(n, left + BLOCK_SIZE);
                sort(result.begin() + left, result.begin() + right);
            }
        }
    }
    return result;
}
string format_csv_number(double value) {
    ostringstream stream;
    stream << fixed << setprecision(3) << value;
    string result = stream.str();
    replace(result.begin(), result.end(), '.', ',');
    return result;
}
int main() {
    using Clock = chrono::steady_clock;
    const vector<int> sizes = {10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000};
    const vector<DataType> types = {
        DataType::Random,
        DataType::Sorted,
        DataType::Reversed,
        DataType::PartiallySorted
    };
    const int TESTS_PER_SIZE = 1000;
    mt19937 generator(20261128);
    ofstream csv("benchmark_results.csv");
    if (!csv) {
        cerr << "Cannot create benchmark_results.csv\n";
        return 1;
    }
    csv << "data_type;size;tests;introsort;timsort;std_sort\n";
    cout << "Data type          N       Introsort(us)    Timsort(us)    std::sort(us)\n";
    cout << string(78, '-') << '\n';
    for (DataType type : types) {
        for (int n : sizes) {
            vector<vector<int>> inputs;
            inputs.reserve(TESTS_PER_SIZE);

            for (int i = 0; i < TESTS_PER_SIZE; ++i) {
                inputs.push_back(make_data(n, type, generator));
            }

            vector<vector<int>> intro_data = inputs;
            vector<vector<int>> tim_data = inputs;
            vector<vector<int>> std_data = inputs;

            TimsortWorkspace workspace(static_cast<size_t>(n));

            auto begin = Clock::now();
            for (vector<int>& values : intro_data) {
                introsort(values);
            }
            auto end = Clock::now();
            double intro_total = chrono::duration<double, micro>(end - begin).count();

            begin = Clock::now();
            for (vector<int>& values : tim_data) {
                timsort(values, workspace);
            }
            end = Clock::now();
            double tim_total = chrono::duration<double, micro>(end - begin).count();

            begin = Clock::now();
            for (vector<int>& values : std_data) {
                sort(values.begin(), values.end());
            }
            end = Clock::now();
            double std_total = chrono::duration<double, micro>(end - begin).count();

            for (int i = 0; i < TESTS_PER_SIZE; ++i) {
                if (!is_sorted(intro_data[i].begin(), intro_data[i].end()) ||
                    !is_sorted(tim_data[i].begin(), tim_data[i].end()) ||
                    !is_sorted(std_data[i].begin(), std_data[i].end()) ||
                    intro_data[i] != std_data[i] ||
                    tim_data[i] != std_data[i]) {
                    cerr << "Error: sorting correctness check failed for "
                        << data_type_name(type) << ", n = " << n << ", test = " << i << '\n';
                    return 1;
                }
            }

            double intro_average = intro_total / TESTS_PER_SIZE;
            double tim_average = tim_total / TESTS_PER_SIZE;
            double std_average = std_total / TESTS_PER_SIZE;

            string type_name = data_type_name(type);
            cout << type_name;
            cout << string(type_name.size() < 19 ? 19 - type_name.size() : 1, ' ');
            cout << n << "\t" << intro_average << "\t\t"
                << tim_average << "\t\t" << std_average << '\n';

            csv << type_name << ';' << n << ';' << TESTS_PER_SIZE << ';'
                << format_csv_number(intro_average) << ';' << format_csv_number(tim_average) << ';'
                << format_csv_number(std_average) << '\n';
        }
    }
    return 0;
}