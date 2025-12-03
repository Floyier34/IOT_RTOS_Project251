#include "tinyml.h"

// Globals, for the convenience of one-shot setup.
namespace
{
    tflite::ErrorReporter *error_reporter = nullptr;
    const tflite::Model *model = nullptr;
    tflite::MicroInterpreter *interpreter = nullptr;
    TfLiteTensor *input = nullptr;
    TfLiteTensor *output = nullptr;
    constexpr int kTensorArenaSize = 8 * 1024; // Adjust size based on your model
    uint8_t tensor_arena[kTensorArenaSize];

    //------------------------------------------------------------------------//
    constexpr uint8_t kNumTargetClasses = 3;
    const char *const kClassLabels[kNumTargetClasses] = {
        "cool_dry",
        "normal",
        "hot_humid"};

    enum class ReferenceClass : uint8_t
    {
        CoolDry = 0,
        Normal = 1,
        HotHumid = 2
    };

    ReferenceClass deriveReferenceClass(float temperature, float humidity)
    {
        if (temperature >= 30.0f || humidity >= 70.0f)
        {
            return ReferenceClass::HotHumid;
        }
        if (temperature <= 20.0f && humidity <= 40.0f)
        {
            return ReferenceClass::CoolDry;
        }
        return ReferenceClass::Normal;
    }
    //------------------------------------------------------------------------//
} // namespace

void setupTinyML()
{
    Serial.println("TensorFlow Lite Init....");
    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;

    model = tflite::GetModel(dht_anomaly_model_tflite); // g_model_data is from model_data.h
    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
        error_reporter->Report("Model provided is schema version %d, not equal to supported version %d.",
                               model->version(), TFLITE_SCHEMA_VERSION);
        return;
    }

    static tflite::AllOpsResolver resolver;
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
    interpreter = &static_interpreter;

    TfLiteStatus allocate_status = interpreter->AllocateTensors();
    if (allocate_status != kTfLiteOk)
    {
        error_reporter->Report("AllocateTensors() failed");
        return;
    }

    input = interpreter->input(0);
    output = interpreter->output(0);

    Serial.println("TensorFlow Lite Micro initialized on ESP32.");
}

void tiny_ml_task(void *pvParameters)
{
    //------------------------------------------------------------------------//
    static uint32_t mlTotalSamples = 0;
    static uint32_t mlCorrectSamples = 0;
    static uint32_t lastAccuracyReport = 0;
    constexpr uint32_t kAccuracyReportIntervalMs = 30000;
    //------------------------------------------------------------------------//
    
    setupTinyML();

    while (1)
    {

        // Prepare input data (e.g., sensor readings)
        // For a simple example, let's assume a single float input
        input->data.f[0] = glob_temperature;
        input->data.f[1] = glob_humidity;

        // Run inference
        TfLiteStatus invoke_status = interpreter->Invoke();
        if (invoke_status != kTfLiteOk)
        {
            error_reporter->Report("Invoke failed");
            return;
        }

        // Get and process output
        float result = output->data.f[0];
        Serial.print("Inference result: ");
        Serial.println(result);

    //------------------------------------------------------------------------//
        int predictedIndex = 0;
        float predictedScore = output->data.f[0];
        int numClasses = 1;
        if (output->dims && output->dims->size > 0)
        {
            numClasses = output->dims->data[output->dims->size - 1];
        }
        numClasses = max(1, min(numClasses, static_cast<int>(kNumTargetClasses)));

        for (int i = 1; i < numClasses; ++i)
        {
            const float score = output->data.f[i];
            if (score > predictedScore)
            {
                predictedScore = score;
                predictedIndex = i;
            }
        }

        const ReferenceClass reference = deriveReferenceClass(glob_temperature, glob_humidity);
        const int referenceIndex = static_cast<int>(reference);

        mlTotalSamples++;
        if (predictedIndex == referenceIndex)
        {
            mlCorrectSamples++;
        }     
        Serial.printf("[TinyML] Pred=%s (%.2f) | Ref=%s | Running %lu/%lu\n",
                      kClassLabels[predictedIndex],
                      predictedScore,
                      kClassLabels[referenceIndex],
                      mlCorrectSamples,
                      mlTotalSamples);
        //------------------------------------------------------------------------//

        const uint32_t now = millis();
        if (now - lastAccuracyReport >= kAccuracyReportIntervalMs)
        {
            const float accuracy = (mlTotalSamples == 0) ? 0.0f
                                                         : (static_cast<float>(mlCorrectSamples) / mlTotalSamples) * 100.0f;
            Serial.printf("[TinyML] Rolling accuracy: %.2f%% over %lu samples\n",
                          accuracy,
                          mlTotalSamples);
            lastAccuracyReport = now;
        }

        vTaskDelay(5000);
    }
}