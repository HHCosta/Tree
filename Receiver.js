const axios = require('axios'); // npm install axios --save
const FormData = require('form-data'); // npm install form-data --save

const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');

const port = new SerialPort({
  // path: 'COM3',
  path: 'COM5',
  baudRate: 9600,
  autoOpen: false
});

const parser = port.pipe(new ReadlineParser({ delimiter: '\r\n' }));

port.open((err) => {
  if (err) {
    return console.log('Erro ao abrir porta:', err.message);
  }
  console.log('Porta serial aberta com sucesso');
});

parser.on('data', (data) => {
  console.log('Dados recebidos:', data);
 
  // Processar dados CSV
  if (data.startsWith('CSV_HEADER:')) {
    console.log('Cabeçalho CSV:', data);
  } else if (!data.includes('Iniciando') && !data.includes('Aguardando')) {
    // Processar linha de dados
    const valores = data.split(',');
    console.log('Dados processados:', {
      timestamp: valores[0],
      header: valores[1],
      deviceId: valores[2],
      umidadeAr: parseFloat(valores[3]),
      temperaturaAr: parseFloat(valores[4]),
      temperaturaSolo: parseFloat(valores[5]),
      umidadeSolo: parseInt(valores[6]),
      dap: parseFloat(valores[7]),
      soloSeco: valores[8]
    });
    upload(valores);
  }
});

port.on('error', (err) => {
  console.log('Erro:', err.message);
});

function upload(data)
{
  const googleForm = "https://docs.google.com/forms/u/0/d/e/1FAIpQLScOdZb1bbq0Ts9pKuMbQcEa1tA7tRQQgO8kuquFpXHAkkrzNw/formResponse";

  const fieldHeader = "entry.925412192";
  const fieldDeviceId = "entry.620667989";
  const fieldUmidadeAr = "entry.2063656988";
  const fieldTemperaturaAr = "entry.627908919";
  const fieldTemperaturaSolo = "entry.1585397489";
  const fieldUmidadeSolo = "entry.1757822192";
  const fieldDAP = "entry.1162111221";
  const fieldSoloSeco = "entry.453624323";

  const form = new FormData();

  form.append(fieldHeader, data[1]);
  form.append(fieldDeviceId, data[2]);
  form.append(fieldUmidadeAr, parseFloat(data[3]));
  form.append(fieldTemperaturaAr, parseFloat(data[4]));
  form.append(fieldTemperaturaSolo, parseFloat(data[5]));
  form.append(fieldUmidadeSolo, parseFloat(data[6]));
  form.append(fieldDAP, parseFloat(data[7]));
  form.append(fieldSoloSeco, data[8]);      

  submitViaGoogleForm(googleForm, form);

}

async function submitViaGoogleForm(formUrl, form)
{
    try
    {
        const response = await axios.post(formUrl, form,
        {
            headers:
            {
                ...form.getHeaders(),
                'User-Agent': 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36'
            },
            maxRedirects: 0 // Google Forms redirects, so we need to handle this
        });

        console.log('Form submitted successfully');
        return response.data;
    }
    catch (error)
    {
        // Google Forms returns a redirect, which axios sees as an error
        // But the submission is usually successful
        if (error.response && error.response.status === 302)
        {
            console.log('Form submitted successfully (redirect detected)');
            return {
                success: true,
                redirected: true
            };
        }
        console.error('Error submitting form:', error.message);
        throw error;
    }
}

