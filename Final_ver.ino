#define BLYNK_TEMPLATE_ID "TMPL2mDAzqZ8h"
#define BLYNK_TEMPLATE_NAME "esp32 no blynk bullshit"
#define BLYNK_AUTH_TOKEN "qrmFnGjYW2bG_MHQIGIMKFHNJeidcbmw"

#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>


using mtime_t = decltype(millis());

// as definições abaixo permitem escrever   variavel = 3_dia; ou 1.5_hour; onde a variavel salva em milisegundos
constexpr mtime_t operator"" _day(unsigned long long time){ return time * (1000 * 60 * 60 * 24); }
constexpr mtime_t operator"" _hour(unsigned long long time){ return time * (60*60*1000); }
constexpr mtime_t operator"" _minute(unsigned long long time){ return time * (1000 * 60); }
constexpr mtime_t operator"" _second(unsigned long long time){return time * (1000);}

constexpr mtime_t operator"" _day(long double time){ return mtime_t(time * (1000 * 60 * 60 * 24)); }
constexpr mtime_t operator"" _hour(long double time){ return mtime_t(time * (60*60*1000)); }
constexpr mtime_t operator"" _minute(long double time){ return mtime_t(time * (1000 * 60)); }
constexpr mtime_t operator"" _second(long double time){return mtime_t(time * (1000));}

constexpr char ssid[] = "Visitantes";
constexpr char pass[] = "";

// defeniçoes usadas, mude de acordo ccom a necessidade.
// * observação variaveis constexpr não podem ser alteradas após copiladas (enviada ao arduino), as mesmas tanbêm deixam de ser variaveis após copilação, se tornamdo valores imediatos (estudar opcode)

constexpr int8_t sensor_pin = 4; // pino do sensor de temperatura 

constexpr mtime_t time_to_kill = 2_hour; // tempo necessario de temperatura elevada para matar os germes
constexpr mtime_t time_to_infect = 30_day; // tempo para a agua estar perigosa

constexpr int8_t bacteria_minimal_temperature = 20; // temperatura minima para as bacterias se reproduzirem
constexpr int8_t bacteria_maximal_temperature = 45; // temperatura maxima para ass bacterias de reproduzirem

constexpr mtime_t dellay_comunication = 1_second; // coloque o do ada fruit por eu lembrar de cabeça

constexpr mtime_t time_t_MAX = 0xFFFFFFFF; // maior valor que um inteiro sem sinal de quatro bytes pode assumir
constexpr mtime_t time_t_MIN = 0x00000000; // menor calor que um inteiro sem sinal de quatro bytes pode assumir

constexpr float max_sensor_temperature = 100.0;
constexpr float min_sensor_temperature = -50.0;

// variaveis usadas
bool was_out_of_thermal_range = true; // indica se o codigo está em região de perigo
bool unsafe = false; // indica se a agua está perigosa

mtime_t time_going_out_range = 0; // tempo que o codigo entrou em uma temperatura que mata bacteria
mtime_t time_going_in_range = 0; // tempo que o codigo entrou em uma temperatura que reproduz bacteria

double temp;

BlynkTimer timer;

OneWire oneWire(sensor_pin);
DallasTemperature sensor(&oneWire);


// pega temperatura, fazendo filtragem
float temperaturas[8] = {};
float mean_temp = {};



float get_temp_mean(){
  static int8_t index = 0;
  

  sensor.requestTemperatures();
  float sensor_data = sensor.getTempCByIndex(0);
  
  if(sensor_data > max_sensor_temperature || sensor_data < min_sensor_temperature){ return mean_temp; } // saida rapida caso os dados sejam invalidos para os limites do sensor
  
  // já que a media é a soma pela divisão, distribuimos a divião pelos elementos individuais. Podemos subtrair um elemento da média para remover sua contribuição a mesma. Somando o novo.
  // ambos dividido pela quantidade de elementos (8). Pois na média já foi feita a divisão
  mean_temp += (sensor_data - temperaturas[index])/8;

  temperaturas[index] = sensor_data;
  index = (index + 1) % 8; // "% 8" se torn "& 7"
  
  return mean_temp;
}


// checa se a temperatura está fora da faixa termal da bacteria
inline bool is_out_of_range(const float& temperature){
  return temperature > bacteria_maximal_temperature || temperature < bacteria_minimal_temperature;
}


void measure_data(){
   // variaveis que são usadas nesse escopo, lembrando que o escopo começa com { e termina com }, toda e qualquer variavel criada em um escopo morre quando o mesmo acaba
   // inicializamos como estatica para elas não morrerem com o fim do escopo
  static mtime_t now = 0;
  static bool out_of_range = false;
  static bool killed = false;
  

  // inicializando as variaveis para esse loop
  //pega o momento exato atual
  now = millis();
  //pega os dados do sensor termico
  temp = get_temp_mean();

  // verifica se a temperatura está correta
  out_of_range = is_out_of_range(temp); 


 
  if(was_out_of_thermal_range){
    
    if(!killed){
      killed = time_difference(time_going_out_range, now) > time_to_kill;
      unsafe = killed ? false : unsafe;
    }

    if(!out_of_range && killed){
      time_going_in_range = now;
      killed = false;
    }

  }
  else{ 
    unsafe = time_difference(time_going_in_range, now) > time_to_infect;
    if(out_of_range){
      time_going_out_range = now;
    }
  }

  was_out_of_thermal_range = out_of_range;
  
  Blynk.virtualWrite(V0, temp);
  Blynk.virtualWrite(V1, unsafe);
}

mtime_t time_difference(const mtime_t& m0, const mtime_t& m1){
  // o tipo time_t só tem espaço para armazenar 35 dias, logo o valor do dia 36 é igual ao do dia 1. Fazendo o dia 36 menor que o dia 35
  if(m0 > m1){
    return (time_t_MAX - m0) + m1 + 1; // eu não vou explicar a formula, eu precisaria de dois paragrafos e estou com preguiça. Se quiser pareder pesquisem sobre overflow
  }else{
    return m1 - m0;
  }
}

void setup() {
  Serial.begin(115200);

  sensor.begin();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(dellay_comunication, measure_data);
 

  sensor.requestTemperatures();
  mean_temp = sensor.getTempCByIndex(0);
  for(int i = 0; i < 8; i++){
    temperaturas[i] = mean_temp; // inicializa todos os valores com a primeira medida
  }

  was_out_of_thermal_range = is_out_of_range(mean_temp);
  time_going_in_range = time_going_out_range = 0;
}

void loop() {
  Blynk.run();
  timer.run();
}

