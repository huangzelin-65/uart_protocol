################################################################################
# 自动生成的文件。不要编辑！
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# 将这些工具调用的输入和输出添加到构建变量 
C_SRCS += \
../my_task/Src/gui.c \
../my_task/Src/lcd.c \
../my_task/Src/my_delay.c 

OBJS += \
./my_task/Src/gui.o \
./my_task/Src/lcd.o \
./my_task/Src/my_delay.o 

C_DEPS += \
./my_task/Src/gui.d \
./my_task/Src/lcd.d \
./my_task/Src/my_delay.d 


# 每个子目录必须为构建它所贡献的源提供规则
my_task/Src/%.o my_task/Src/%.su my_task/Src/%.cyclo: ../my_task/Src/%.c my_task/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I"C:/STM32/uart_protocol/my_task/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-my_task-2f-Src

clean-my_task-2f-Src:
	-$(RM) ./my_task/Src/gui.cyclo ./my_task/Src/gui.d ./my_task/Src/gui.o ./my_task/Src/gui.su ./my_task/Src/lcd.cyclo ./my_task/Src/lcd.d ./my_task/Src/lcd.o ./my_task/Src/lcd.su ./my_task/Src/my_delay.cyclo ./my_task/Src/my_delay.d ./my_task/Src/my_delay.o ./my_task/Src/my_delay.su

.PHONY: clean-my_task-2f-Src

