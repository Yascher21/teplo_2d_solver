#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Визуализация результатов решателя уравнения теплопроводности
"""

import numpy as np
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D
import pandas as pd
import sys

def load_temperature_data(filename):
    """Загружает данные температуры из CSV файла"""
    try:
        data = pd.read_csv(filename)
        return data
    except FileNotFoundError:
        print(f"Ошибка: Файл {filename} не найден!")
        return None

def plot_heatmap(data, title="Распределение температуры"):
    """Создает 2D тепловую карту"""
    # Преобразуем в матрицу
    N = int(np.sqrt(len(data)))
    temp_matrix = data['temperature'].values.reshape((N, N))
    
    fig, ax = plt.subplots(figsize=(10, 8))
    im = ax.imshow(temp_matrix, cmap='hot', origin='lower', interpolation='bilinear')
    ax.set_title(title, fontsize=14, fontweight='bold')
    ax.set_xlabel('X координата')
    ax.set_ylabel('Y координата')
    
    cbar = plt.colorbar(im, ax=ax)
    cbar.set_label('Температура', rotation=270, labelpad=15)
    
    plt.tight_layout()
    return fig

def plot_3d_surface(data, title="3D распределение температуры"):
    """Создает 3D поверхность температуры"""
    # Преобразуем в матрицу
    N = int(np.sqrt(len(data)))
    temp_matrix = data['temperature'].values.reshape((N, N))
    
    # Создаем координаты
    x = np.linspace(0, 1, N)
    y = np.linspace(0, 1, N)
    X, Y = np.meshgrid(x, y)
    
    fig = plt.figure(figsize=(12, 8))
    ax = fig.add_subplot(111, projection='3d')
    
    surf = ax.plot_surface(X, Y, temp_matrix, cmap='hot', alpha=0.9, edgecolor='none')
    ax.set_title(title, fontsize=14, fontweight='bold')
    ax.set_xlabel('X')
    ax.set_ylabel('Y')
    ax.set_zlabel('Температура')
    
    fig.colorbar(surf, ax=ax, shrink=0.5)
    
    return fig

def plot_cross_sections(data):
    """Рисует поперечные сечения по осям X и Y"""
    N = int(np.sqrt(len(data)))
    temp_matrix = data['temperature'].values.reshape((N, N))
    
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 5))
    
    # Сечение по середине (вертикальное)
    mid = N // 2
    x_coords = np.linspace(0, 1, N)
    
    ax1.plot(x_coords, temp_matrix[mid, :], 'b-', linewidth=2, label='Y = 0.5')
    ax1.plot(x_coords, temp_matrix[:, mid], 'r-', linewidth=2, label='X = 0.5')
    ax1.set_xlabel('Координата')
    ax1.set_ylabel('Температура')
    ax1.set_title('Поперечные сечения через центр')
    ax1.grid(True, alpha=0.3)
    ax1.legend()
    
    # Профиль от центра
    center_temp = temp_matrix[mid, mid]
    distances = np.linspace(0, np.sqrt(2)/2, mid)
    profiles = []
    
    for i in range(mid):
        profiles.append(temp_matrix[mid+i, mid])
    
    ax2.plot(distances, profiles, 'g-', linewidth=2, marker='o', markersize=4)
    ax2.set_xlabel('Расстояние от центра')
    ax2.set_ylabel('Температура')
    ax2.set_title('Профиль температуры от центра')
    ax2.grid(True, alpha=0.3)
    
    plt.tight_layout()
    return fig

def print_statistics(data):
    """Выводит статистику по температурным данным"""
    temps = data['temperature']
    
    print("\n=== Статистика температурного поля ===")
    print(f"Максимальная температура: {temps.max():.6f}")
    print(f"Минимальная температура: {temps.min():.6f}")
    print(f"Средняя температура: {temps.mean():.6f}")
    print(f"Стандартное отклонение: {temps.std():.6f}")
    
    # Найдем точку максимума
    max_idx = temps.idxmax()
    N = int(np.sqrt(len(data)))
    i_max = int(data.loc[max_idx, 'i'])
    j_max = int(data.loc[max_idx, 'j'])
    print(f"Максимум при i={i_max}, j={j_max}")

def main():
    if len(sys.argv) < 2:
        filename = "output/temperature_data.csv"
        print(f"Использую файл по умолчанию: {filename}")
    else:
        filename = sys.argv[1]
    
    print(f"Загружаю данные из {filename}...")
    data = load_temperature_data(filename)
    
    if data is None:
        return
    
    print_statistics(data)
    
    # Создаем визуализации
    print("\nСоздаю графики...")
    
    fig1 = plot_heatmap(data, "Тепловая карта распределения температуры")
    fig1.savefig('output/heatmap.png', dpi=150, bbox_inches='tight')
    print("Тепловая карта сохранена в output/heatmap.png")
    
    fig2 = plot_3d_surface(data, "3D поверхность распределения температуры")
    fig2.savefig('output/3d_surface.png', dpi=150, bbox_inches='tight')
    print("3D график сохранен в output/3d_surface.png")
    
    fig3 = plot_cross_sections(data)
    fig3.savefig('output/cross_sections.png', dpi=150, bbox_inches='tight')
    print("Поперечные сечения сохранены в output/cross_sections.png")
    
    print("\nВизуализация завершена!")
    print("Все изображения сохранены в папке 'output/'")
    
    # Показываем графики
    try:
        plt.show()
    except:
        print("Не удалось отобразить графики в интерактивном режиме")

if __name__ == "__main__":
    main()
