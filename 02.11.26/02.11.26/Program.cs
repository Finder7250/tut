using System;

namespace MemoryManagementDemo
{
    class DynamicObject
    {
        public string Name { get; set; }

        public DynamicObject(string name)
        {
            Name = name;
            Console.WriteLine($"[Конструктор] Объект '{Name}' создан в управляемой куче.");
        }

        ~DynamicObject()
        {
            Console.WriteLine($"[Деструктор] Объект '{Name}' уничтожен сборщиком мусора.");
        }
    }

    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("--- Начало работы программы ---");

            DynamicObject myObj = new DynamicObject("Тестовый объект");

            myObj = null;

            Console.WriteLine("Вызов сборщика мусора (GC.Collect)...");
            GC.Collect();
            GC.WaitForPendingFinalizers();

            Console.WriteLine("--- Конец работы программы ---");
            Console.ReadLine();
        }
    }
}