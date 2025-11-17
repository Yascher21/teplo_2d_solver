// Написать явную схему для решения двумерного уравнения теплопроводности
// с возможностью ввода параметров, сохранения и загрузки состояния
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <iomanip>
#include <codecvt>
#include <locale>
#include <cmath>

#ifdef _WIN32
    #include <windows.h>
#endif

using namespace std;

// Тип граничного условия
enum BoundaryType {
    DIRICHLET = 1,   // 1-го рода: u = известное значение
    NEUMANN = 2       // 2-го рода: ∂u/∂n = известный поток
};

// Тип функционального граничного условия
enum BoundaryFunctionType {
    LINEAR = 0,        // линейная: a*x + b (или a*y + b)
    SINE = 1,          // синус: a*sin(b*x) + c (или a*sin(b*y) + c)
    COSINE = 2,        // косинус: a*cos(b*x) + c (или a*cos(b*y) + c)
    PARABOLIC = 3,     // парабола: a*x^2 + b*x + c (или a*y^2 + b*y + c)
    EXPONENTIAL = 4,   // экспонента: a*exp(b*x) + c (или a*exp(b*y) + c)
    GAUSSIAN = 5       // Гаусс: a*exp(-(x-b)^2/c^2) (или для y)
};

struct BoundaryCondition {
    BoundaryType type;      // тип граничного условия (Дирихле или Нейман)
    double value;           // значение (для константы)
    
    // Для функциональных условий
    BoundaryFunctionType func_type;  // тип функции
    double param_a;         // параметр a
    double param_b;         // параметр b
    double param_c;         // параметр c
    bool is_function;       // использовать функцию?
};

struct BoundaryConditions {
    BoundaryCondition left;     // левая граница (x = 0)
    BoundaryCondition right;    // правая граница (x = 1)
    BoundaryCondition bottom;   // нижняя граница (y = 0)
    BoundaryCondition top;      // верхняя граница (y = 1)
};

// Функция для включения поддержки UTF-8 в Windows консоли
void enable_utf8_console() {
    #ifdef _WIN32
        // Устанавливаем кодировку консоли на UTF-8
        SetConsoleCP(65001);           // Входной буфер
        SetConsoleOutputCP(65001);     // Выходной буфер
    #endif
    
    // Устанавливаем локаль UTF-8 для всех потоков
    try {
        cout.imbue(locale(locale(), new codecvt_utf8<wchar_t>));
    } catch (...) {
        // Игнорируем ошибки, если локаль недоступна
    }
}

struct SimulationState {
    int N;           // размер сетки
    int current_step; // текущий временной шаг
    double c;        // коэффициент теплопроводности
    double tau;      // временной шаг
    double h;        // пространственный шаг
    double *data;    // текущее состояние температуры
};

void explicit_integrate_heat_equation(double *u, int N, int num_steps, double c, double tau, double h, const BoundaryConditions& bc);
void save_checkpoint(const string& filename, const SimulationState& state);
bool load_checkpoint(const string& filename, SimulationState& state);
void save_temperature_data(const string& filename, const double *u, int N);
void load_initial_conditions_from_file(double *u, int N, const string& filename);
void input_parameters(int& N, int& total_steps, double& c, double& tau, double& h);
void input_boundary_conditions(BoundaryConditions& bc);
void apply_boundary_conditions(double *u, int N, double h, const BoundaryConditions& bc);
void print_grid_sample(const double *u, int N, int sample_size = 10);
void print_boundary_conditions(const BoundaryConditions& bc);

// Функция для вычисления значения граничного условия в точке
double evaluate_boundary_function(const BoundaryCondition& bc, double coord) {
    if (!bc.is_function) {
        return bc.value;  // константа
    }
    
    switch (bc.func_type) {
        case LINEAR:
            return bc.param_a * coord + bc.param_b;
        case SINE:
            return bc.param_a * sin(bc.param_b * coord) + bc.param_c;
        case COSINE:
            return bc.param_a * cos(bc.param_b * coord) + bc.param_c;
        case PARABOLIC:
            return bc.param_a * coord * coord + bc.param_b * coord + bc.param_c;
        case EXPONENTIAL:
            return bc.param_a * exp(bc.param_b * coord) + bc.param_c;
        case GAUSSIAN:
            return bc.param_a * exp(-((coord - bc.param_b) * (coord - bc.param_b)) / (bc.param_c * bc.param_c));
        default:
            return bc.value;
    }
}

int main()
{
    // Включаем поддержку UTF-8
    enable_utf8_console();
    
    int choice;
    cout << "=== Решатель двумерного уравнения теплопроводности ===" << endl;
    cout << "1. Начать новый расчет" << endl;
    cout << "2. Продолжить расчет из контрольной точки" << endl;
    cout << "Выберите опцию (1 или 2): ";
    cin >> choice;

    SimulationState state;
    int total_steps;

    if (choice == 2) {
        // Загрузить из контрольной точки
        cout << "\nВведите имя файла контрольной точки (например, 'checkpoint.bin'): ";
        string checkpoint_file;
        cin.ignore();
        getline(cin, checkpoint_file);

        if (load_checkpoint(checkpoint_file, state)) {
            cout << "Контрольная точка успешно загружена!" << endl;
            cout << "Текущий шаг: " << state.current_step << endl;
            cout << "Введите количество дополнительных шагов для расчета: ";
            cin >> total_steps;
        } else {
            cout << "Ошибка при загрузке контрольной точки!" << endl;
            return 1;
        }
    } else {
        // Начать новый расчет
        int N;
        double c, tau, h;
        input_parameters(N, total_steps, c, tau, h);

        state.N = N;
        state.current_step = 0;
        state.c = c;
        state.tau = tau;
        state.h = h;
        state.data = new double[N * N];

        // Инициализация начальных условий
        cout << "\nВыберите тип начальных условий:" << endl;
        cout << "1. Горячая точка в центре" << endl;
        cout << "2. Горячая точка в произвольном месте" << endl;
        cout << "3. Загрузить из файла" << endl;
        int init_choice;
        cin >> init_choice;

        if (init_choice == 1) {
            // Центральная горячая точка
            double temp;
            cout << "Введите начальную температуру: ";
            cin >> temp;
            for (int i = 0; i < N; ++i) {
                for (int j = 0; j < N; ++j) {
                    if (i == N/2 && j == N/2) {
                        state.data[i * N + j] = temp;
                    } else {
                        state.data[i * N + j] = 0.0;
                    }
                }
            }
        } else if (init_choice == 2) {
            // Точка в произвольном месте
            int x, y;
            double temp;
            cout << "Введите координаты точки (x y): ";
            cin >> x >> y;
            cout << "Введите начальную температуру: ";
            cin >> temp;

            for (int i = 0; i < N; ++i) {
                for (int j = 0; j < N; ++j) {
                    if (i == x && j == y) {
                        state.data[i * N + j] = temp;
                    } else {
                        state.data[i * N + j] = 0.0;
                    }
                }
            }
        } else if (init_choice == 3) {
            // Загрузить из файла
            string init_file;
            cout << "Введите имя файла с начальными условиями: ";
            cin.ignore();
            getline(cin, init_file);
            load_initial_conditions_from_file(state.data, N, init_file);
        }
    }

    // Ввод граничных условий
    BoundaryConditions bc;
    input_boundary_conditions(bc);
    cout << "\nТекущие граничные условия:" << endl;
    print_boundary_conditions(bc);

    // Выполнить расчет
    cout << "\nНачинаю расчет..." << endl;
    explicit_integrate_heat_equation(state.data, state.N, total_steps, 
                                     state.c, state.tau, state.h, bc);
    state.current_step += total_steps;

    // Вывод результатов
    cout << "\nРасчет завершен!" << endl;
    cout << "Текущий временной шаг: " << state.current_step << endl;

    // Показываем образец сетки
    cout << "\nОбразец полученной сетки (первые 10x10 элементов):" << endl;
    print_grid_sample(state.data, state.N, 10);

    // Сохранение результатов
    cout << "\nСохранение результатов..." << endl;
    save_temperature_data("output/temperature_data.csv", state.data, state.N);
    cout << "Данные сохранены в output/temperature_data.csv" << endl;

    // Сохранение контрольной точки
    cout << "\nХотите сохранить контрольную точку для продолжения расчетов? (y/n): ";
    char save_choice;
    cin >> save_choice;
    if (save_choice == 'y' || save_choice == 'Y') {
        string checkpoint_name;
        cout << "Введите имя файла контрольной точки (например, 'checkpoint.bin'): ";
        cin.ignore();
        getline(cin, checkpoint_name);
        save_checkpoint(checkpoint_name, state);
        cout << "Контрольная точка сохранена в " << checkpoint_name << endl;
    }

    // Освобождение памяти
    delete[] state.data;

    return 0;
}


void explicit_integrate_heat_equation(double *u, int N, int num_steps, double c, double tau, double h, const BoundaryConditions& bc)
{
    // временной цикл
    for (int t = 0; t < num_steps; ++t)
    {
        double *new_u = new double[N*N];
        
        // Внутренние узлы
        for (int i = 1; i < N - 1; ++i) {
            for (int j = 1; j < N - 1; ++j)
            {
                // явная схема
                new_u[i*N + j] = u[i*N + j] + c * tau / (h*h) * (
                    u[(i+1)*N + j] + u[(i-1)*N + j] + 
                    u[i*N + (j+1)] + u[i*N + (j-1)] - 
                    4*u[i*N + j]);
            }
        }
        
        // Применяем граничные условия
        apply_boundary_conditions(new_u, N, h, bc);
        
        // копируем new_u в u
        for (int i = 0; i < N*N; ++i) {
            u[i] = new_u[i];
        }
        delete[] new_u;
        
        // Выводим прогресс
        if ((t + 1) % max(1, num_steps / 10) == 0) {
            cout << "Завершено " << t + 1 << "/" << num_steps << " шагов" << endl;
        }
    }
}

void save_checkpoint(const string& filename, const SimulationState& state)
{
    ofstream file(filename, ios::binary);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << filename << " для записи" << endl;
        return;
    }

    // Сохраняем параметры
    file.write(reinterpret_cast<const char*>(&state.N), sizeof(int));
    file.write(reinterpret_cast<const char*>(&state.current_step), sizeof(int));
    file.write(reinterpret_cast<const char*>(&state.c), sizeof(double));
    file.write(reinterpret_cast<const char*>(&state.tau), sizeof(double));
    file.write(reinterpret_cast<const char*>(&state.h), sizeof(double));

    // Сохраняем данные
    file.write(reinterpret_cast<const char*>(state.data), state.N * state.N * sizeof(double));

    file.close();
    cout << "Контрольная точка успешно сохранена!" << endl;
}

bool load_checkpoint(const string& filename, SimulationState& state)
{
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << filename << " для чтения" << endl;
        return false;
    }

    // Загружаем параметры
    file.read(reinterpret_cast<char*>(&state.N), sizeof(int));
    file.read(reinterpret_cast<char*>(&state.current_step), sizeof(int));
    file.read(reinterpret_cast<char*>(&state.c), sizeof(double));
    file.read(reinterpret_cast<char*>(&state.tau), sizeof(double));
    file.read(reinterpret_cast<char*>(&state.h), sizeof(double));

    // Загружаем данные
    state.data = new double[state.N * state.N];
    file.read(reinterpret_cast<char*>(state.data), state.N * state.N * sizeof(double));

    file.close();
    return true;
}

void save_temperature_data(const string& filename, const double *u, int N)
{
    ofstream file(filename);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << filename << " для записи" << endl;
        return;
    }

    // Заголовок CSV
    file << "i,j,temperature\n";

    // Сохраняем данные
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            file << i << "," << j << "," << fixed << setprecision(6) << u[i*N + j] << "\n";
        }
    }

    file.close();
}

void load_initial_conditions_from_file(double *u, int N, const string& filename)
{
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Ошибка: не удалось открыть файл " << filename << endl;
        cout << "Инициализирую нулевыми условиями..." << endl;
        for (int i = 0; i < N * N; ++i) {
            u[i] = 0.0;
        }
        return;
    }

    // Инициализируем нулями
    for (int i = 0; i < N * N; ++i) {
        u[i] = 0.0;
    }

    string line;
    getline(file, line); // пропускаем заголовок

    // Читаем данные
    int i, j;
    double temp;
    char comma;
    while (file >> i >> comma >> j >> comma >> temp) {
        if (i < N && j < N) {
            u[i*N + j] = temp;
        }
    }

    file.close();
    cout << "Начальные условия успешно загружены из файла!" << endl;
}

void input_parameters(int& N, int& total_steps, double& c, double& tau, double& h)
{
    cout << "\n=== Ввод параметров симуляции ===" << endl;
    
    // Размер сетки N
    cout << "Введите размер сетки N (число узлов по x и y, по умолчанию 101): ";
    cin.ignore();
    string input_str;
    getline(cin, input_str);
    if (!input_str.empty()) {
        try {
            N = stoi(input_str);
            if (N <= 0) N = 101;
        } catch (...) {
            N = 101;
        }
    } else {
        N = 101;
    }

    // Количество временных шагов
    cout << "Введите число временных шагов T (по умолчанию 100): ";
    getline(cin, input_str);
    if (!input_str.empty()) {
        try {
            total_steps = stoi(input_str);
            if (total_steps <= 0) total_steps = 100;
        } catch (...) {
            total_steps = 100;
        }
    } else {
        total_steps = 100;
    }

    // Коэффициент теплопроводности
    cout << "Введите коэффициент теплопроводности c (по умолчанию 0.0024): ";
    getline(cin, input_str);
    if (!input_str.empty()) {
        try {
            c = stod(input_str);
            if (c <= 0) c = 0.0024;
        } catch (...) {
            c = 0.0024;
        }
    } else {
        c = 0.0024;
    }

    // Пространственный шаг
    cout << "Введите пространственный шаг h (по умолчанию 1.0/(N-1)): ";
    getline(cin, input_str);
    if (!input_str.empty()) {
        try {
            h = stod(input_str);
            if (h <= 0) h = 1.0 / (N - 1);
        } catch (...) {
            h = 1.0 / (N - 1);
        }
    } else {
        h = 1.0 / (N - 1);
    }

    tau = 1.0 / (total_steps - 1);

    cout << "\nПараметры:" << endl;
    cout << "  Размер сетки: " << N << "x" << N << endl;
    cout << "  Временных шагов: " << total_steps << endl;
    cout << "  Коэффициент теплопроводности: " << c << endl;
    cout << "  Пространственный шаг h: " << h << endl;
    cout << "  Временной шаг tau: " << tau << endl;
}

void print_grid_sample(const double *u, int N, int sample_size)
{
    int step = max(1, N / sample_size);
    
    for (int i = 0; i < N; i += step) {
        for (int j = 0; j < N; j += step) {
            cout << fixed << setprecision(4) << setw(8) << u[i*N + j] << " ";
        }
        cout << "\n";
    }
}

void input_boundary_conditions(BoundaryConditions& bc)
{
    cout << "\n=== Выбор граничных условий ===" << endl;
    cout << "Для каждой границы выберите тип условия:" << endl;
    cout << "1. Условие Дирихле (1-го рода): u = значение" << endl;
    cout << "2. Условие Неймана (2-го рода): ∂u/∂n = поток" << endl;
    cout << "\n";
    
    // Lambda функция для ввода условия одной границы
    auto input_one_boundary = [](BoundaryCondition& bc, const string& name) {
        cout << name << ":" << endl;
        
        // Валидация выбора типа условия (1 или 2)
        int choice = 0;
        while (choice != 1 && choice != 2) {
            cout << "Тип условия (1 или 2): ";
            cin >> choice;
            if (choice != 1 && choice != 2) {
                cout << "Ошибка! Введите 1 или 2" << endl;
                cin.clear();
                cin.ignore(10000, '\n');
            }
        }
        bc.type = (choice == 2) ? NEUMANN : DIRICHLET;
        
        cout << "Использовать функцию? (1=нет, 2=да): ";
        int func_choice;
        cin >> func_choice;
        cin.ignore(10000, '\n');
        
        if (func_choice == 2) {
            bc.is_function = true;
            cout << "Доступные функции:" << endl;
            cout << "  0. Линейная:      a*x + b" << endl;
            cout << "  1. Синус:         a*sin(b*x) + c" << endl;
            cout << "  2. Косинус:       a*cos(b*x) + c" << endl;
            cout << "  3. Парабола:      a*x^2 + b*x + c" << endl;
            cout << "  4. Экспонента:    a*exp(b*x) + c" << endl;
            cout << "  5. Гаусс:         a*exp(-(x-b)^2/c^2)" << endl;
            cout << "Выберите функцию (0-5): ";
            int f;
            cin >> f;
            bc.func_type = (BoundaryFunctionType)f;
            
            cout << "Введите параметр a: ";
            cin >> bc.param_a;
            
            // Разные функции требуют разные параметры
            if (f == 0) {  // LINEAR: a*x + b
                cout << "Введите параметр b: ";
                cin >> bc.param_b;
                bc.param_c = 0;  // не используется
            } else if (f == 1 || f == 2) {  // SINE, COSINE: a*sin/cos(b*x) + c
                cout << "Введите параметр b: ";
                cin >> bc.param_b;
                cout << "Введите параметр c: ";
                cin >> bc.param_c;
            } else if (f == 3) {  // PARABOLIC: a*x^2 + b*x + c
                cout << "Введите параметр b: ";
                cin >> bc.param_b;
                cout << "Введите параметр c: ";
                cin >> bc.param_c;
            } else if (f == 4) {  // EXPONENTIAL: a*exp(b*x) + c
                cout << "Введите параметр b: ";
                cin >> bc.param_b;
                cout << "Введите параметр c: ";
                cin >> bc.param_c;
            } else if (f == 5) {  // GAUSSIAN: a*exp(-(x-b)^2/c^2)
                cout << "Введите параметр b (центр): ";
                cin >> bc.param_b;
                cout << "Введите параметр c (ширина): ";
                cin >> bc.param_c;
            }
            cin.ignore(10000, '\n');
        } else {
            bc.is_function = false;
            cout << "Введите значение (температура или поток тепла): ";
            cin >> bc.value;
            cin.ignore(10000, '\n');
        }
        cout << "\n";
    };
    
    // Левая граница (x = 0)
    input_one_boundary(bc.left, "ЛЕВАЯ граница (x = 0)");
    
    // Правая граница (x = 1)
    input_one_boundary(bc.right, "ПРАВАЯ граница (x = 1)");
    
    // Нижняя граница (y = 0)
    input_one_boundary(bc.bottom, "НИЖНЯЯ граница (y = 0)");
    
    // Верхняя граница (y = 1)
    input_one_boundary(bc.top, "ВЕРХНЯЯ граница (y = 1)");
}

void apply_boundary_conditions(double *u, int N, double h, const BoundaryConditions& bc)
{
    // Левая граница (j = 0)
    for (int i = 0; i < N; ++i) {
        double y_coord = i * h;
        double bc_value = bc.left.is_function ? 
                         evaluate_boundary_function(bc.left, y_coord) : 
                         bc.left.value;
        
        if (bc.left.type == DIRICHLET) {
            u[i*N + 0] = bc_value;
        } else { // NEUMANN
            if (N > 1) {
                u[i*N + 0] = u[i*N + 1] - bc_value * h;
            }
        }
    }
    
    // Правая граница (j = N-1)
    for (int i = 0; i < N; ++i) {
        double y_coord = i * h;
        double bc_value = bc.right.is_function ? 
                         evaluate_boundary_function(bc.right, y_coord) : 
                         bc.right.value;
        
        if (bc.right.type == DIRICHLET) {
            u[i*N + (N-1)] = bc_value;
        } else { // NEUMANN
            if (N > 1) {
                u[i*N + (N-1)] = u[i*N + (N-2)] + bc_value * h;
            }
        }
    }
    
    // Нижняя граница (i = 0)
    for (int j = 0; j < N; ++j) {
        double x_coord = j * h;
        double bc_value = bc.bottom.is_function ? 
                         evaluate_boundary_function(bc.bottom, x_coord) : 
                         bc.bottom.value;
        
        if (bc.bottom.type == DIRICHLET) {
            u[0*N + j] = bc_value;
        } else { // NEUMANN
            if (N > 1) {
                u[0*N + j] = u[1*N + j] - bc_value * h;
            }
        }
    }
    
    // Верхняя граница (i = N-1)
    for (int j = 0; j < N; ++j) {
        double x_coord = j * h;
        double bc_value = bc.top.is_function ? 
                         evaluate_boundary_function(bc.top, x_coord) : 
                         bc.top.value;
        
        if (bc.top.type == DIRICHLET) {
            u[(N-1)*N + j] = bc_value;
        } else { // NEUMANN
            if (N > 1) {
                u[(N-1)*N + j] = u[(N-2)*N + j] + bc_value * h;
            }
        }
    }
}

void print_boundary_conditions(const BoundaryConditions& bc)
{
    auto print_bc = [](const BoundaryCondition& bc, const string& name) {
        cout << "│ " << setw(14) << left << name;
        cout << (bc.type == DIRICHLET ? "u=" : "∂u/∂n=") << " ";
        
        if (bc.is_function) {
            string func_name;
            switch (bc.func_type) {
                case LINEAR: func_name = "a*x+b"; break;
                case SINE: func_name = "a*sin(b*x)+c"; break;
                case COSINE: func_name = "a*cos(b*x)+c"; break;
                case PARABOLIC: func_name = "a*x²+b*x+c"; break;
                case EXPONENTIAL: func_name = "a*exp(b*x)+c"; break;
                case GAUSSIAN: func_name = "a*exp(-(x-b)²/c²)"; break;
                default: func_name = "?"; break;
            }
            cout << func_name << " (a=" << bc.param_a << ",b=" << bc.param_b 
                 << ",c=" << bc.param_c << ")";
        } else {
            cout << fixed << setprecision(3) << bc.value;
        }
        cout << setw(1) << "│" << endl;
    };
    
    cout << "┌──────────────────────────────────────────────────────────────┐" << endl;
    print_bc(bc.left, "ЛЕВАЯ (x=0):");
    print_bc(bc.right, "ПРАВАЯ (x=1):");
    print_bc(bc.bottom, "НИЖНЯЯ (y=0):");
    print_bc(bc.top, "ВЕРХНЯЯ (y=1):");
    cout << "└──────────────────────────────────────────────────────────────┘" << endl;
}