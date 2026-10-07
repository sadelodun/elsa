  #include <linux/module.h>
  #include <linux/gpio/consumer.h>
  #include <linux/platform_device.h>
  #include <linux/of.h>
   
  static int elsa_gpio_probe(struct platform_device *pdev)
  {
          struct gpio_desc *gpin;
  
          dev_info(&pdev->dev, "ELSA GPIO probe()\n");
  
          gpin = devm_gpiod_get(&pdev->dev, "gpin", GPIOD_OUT_LOW);
          if (IS_ERR(gpin))
                  return dev_err_probe(&pdev->dev, PTR_ERR(gpin),
                                  "failed to get LED GPIO\n");
  
          gpiod_set_value(gpin, 1);
  
          dev_info(&pdev->dev, "GPIO is ON\n");
  
         return 0;
  }
  
  static const struct of_device_id elsa_gpio_of_match[] = {
          { .compatible = "elsa,my-gpio"},
          {}
  };
 
  MODULE_DEVICE_TABLE(of, elsa_gpio_of_match);
  
  static struct platform_driver elsa_gpio_driver = {
          .probe = elsa_gpio_probe,
          .driver = {
                  .name = "elsa-gpio",
                  .of_match_table = elsa_gpio_of_match,
          },
  };
  
  module_platform_driver(elsa_gpio_driver);
  
  MODULE_LICENSE("GPL");
  MODULE_AUTHOR("Sunday");
  MODULE_DESCRIPTION("ELSA GPIO learning driver");

