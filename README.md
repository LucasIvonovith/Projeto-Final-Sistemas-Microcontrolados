# Projeto-Final-Sistemas-Microcontrolados
Este repositório corresponde aos códigos utilizados para confecção do projeto final da matéria de sistemas microcontrolados da dupla Anna Beatriz da Silva Mascarenhas e Lucas Ivonovith Peixoto Vilas Boas

# Instruções de Compilação e Gravação

## 1. Compilação

1. Instale o MPLAB X IDE e o compilador MPLAB XC8.
2. Abra o projeto pelo arquivo `.X` no MPLAB X IDE.
3. Verifique se o dispositivo selecionado é o PIC18F4550.
4. Selecione a configuração `default`.
5. Execute **Clean and Build Project** para compilar o firmware.
6. O arquivo HEX será gerado em:

```text
dist/default/production/
```

## 2. Gravação na placa ACEPIC PRO V3

A gravação é realizada utilizando o bootloader AN1310 da Microchip.

1. Conecte a placa ao computador pela interface USB-serial.
2. Configure as chaves DIP e os jumpers da placa conforme as instruções do manual para utilização do bootloader.
3. Abra o software AN1310 e estabeleça a comunicação com o microcontrolador.
4. Utilize a opção de escrita para selecionar o arquivo `.production.hex` gerado na compilação.
5. Aguarde a confirmação de gravação bem-sucedida.
6. Utilize o comando de execução para iniciar o firmware na placa.

## 3. Simulação no PICSimLab

1. Abra o PICSimLab e selecione uma configuração compatível com o PIC18F4550.
2. Carregue o arquivo `.production.hex` gerado pelo MPLAB X IDE.
3. Inicie a simulação.
