#include <cstdlib>
#include <string>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>
using namespace std;

const int arrays = 100, queries = 100;

int linear_search(const vector<int>& arr, int key)
{
	int n = int(arr.size());

	for (int i = 0; i < n; i++)
		if (arr[i] == key)
			return i;

	return -1;
}

int binary_search(const vector<int>& arr, int key)
{
	int left = 0, right = int(arr.size()) - 1;

	while (left <= right) {
		int middle = left + (right - left) / 2;
		if (arr[middle] == key)
			return middle;
		if (arr[middle] < key)
			left = middle + 1;
		else
			right = middle - 1;
	}
	return -1;
}

// В массиве только чётные числа. Соседнее нечётное число точно отсутствует.
void generate(vector<int>& a, vector<int>& hit, vector<int>& miss, mt19937& gen)
{
	uniform_int_distribution<int> step(1, 10), pos(0, int(a.size()) - 1);
	int x = 0;
	for (int& value : a) {
		x += 2 * step(gen);
		value = x;
	}
	for (int i = 0; i < queries; i++) {
		hit[i] = a[pos(gen)];
		miss[i] = a[pos(gen)] + 1;
	}
}

double measure(const vector<int>& arr, const vector<int>& keys, bool binary, bool found)
{
	int res[queries];
	auto start = chrono::steady_clock::now();
	if (binary) {
		for (int i = 0; i < queries; i++)
			res[i] = binary_search(arr, keys[i]);
	} else {
		for (int i = 0; i < queries; i++)
			res[i] = linear_search(arr, keys[i]);
	}
	auto end = chrono::steady_clock::now();

	for (int i = 0; i < queries; i++) {
		int j = res[i];
		if (found && j >= 0 && j < int(arr.size()) && arr[j] == keys[i])
			continue;
		if (!found && j == -1)
			continue;
		cerr << "ошибка поиска" << endl;
		exit(1);
	}
	return chrono::duration<double, nano>(end - start).count() / queries;
}

double mean(vector<double>& t)
{
	sort(t.begin(), t.end());
	int cut = arrays * 5 / 100;
	double sum = 0;
	for (int i = cut; i < arrays - cut; i++)
		sum += t[i];
	return sum / (arrays - 2 * cut);
}

int main()
{
	mt19937 gen(42);
	int sizes[] = {10, 20, 50, 100, 200, 500, 1000, 2000, 5000,
		10000, 20000, 50000, 100000};
	ofstream out("time.csv"), raw("raw.csv");
	if (!out || !raw) {
		cerr << "не удалось создать файлы" << endl;
		return 1;
	}

	string columns = "linear_hit,binary_hit,linear_miss,binary_miss\n";
	out << "n," << columns << fixed << setprecision(2);
	raw << "n,array," << columns << fixed << setprecision(2);

	const bool linear = false, binary = true;
	for (int n : sizes) {
		vector<int> a(n), hit(queries), miss(queries);
		vector<double> lh(arrays), bh(arrays), lm(arrays), bm(arrays);
		for (int i = 0; i < arrays; i++) {
			generate(a, hit, miss, gen);
			// сначала линейный поиск, затем бинарный
			lh[i] = measure(a, hit, linear, true);
			bh[i] = measure(a, hit, binary, true);
			lm[i] = measure(a, miss, linear, false);
			bm[i] = measure(a, miss, binary, false);
			raw << n << ',' << i + 1 << ',' << lh[i] << ',' << bh[i] << ','
				<< lm[i] << ',' << bm[i] << '\n';
		}
		out << n << ',' << mean(lh) << ',' << mean(bh) << ','
			<< mean(lm) << ',' << mean(bm) << '\n';
	}
	out.close();
	raw.close();
	return !out || !raw;
}
