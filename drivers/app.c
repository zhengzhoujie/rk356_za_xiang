#include <linux/module.h>
#include <linux/init.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <linux/pinctrl/consumer.h>
#include <linux/device.h>
#include <linux/clk.h>
#include <linux/gpio/consumer.h>
#include <linux/delay.h>
#include <linux/err.h>
#define pwm_s   0x06
#define pwm_e   0x45
#define PCA9685_MODE1      0x00
#define PCA9685_MODE2      0x01
#define PCA9685_PRESCALE   0xFE

#define PCA9685_SLEEP      0x10
#define PCA9685_RESTART    0x80
struct pwm_text {
    struct i2c_client *client;
    struct gpio_desc *pd;
};
// static inline struct pwm_text *to_imx415_test(struct v4l2_subdev *sd)
// {
// 	return container_of(sd, struct pwm_text, sd);
// }

static int pwm_write_reg(struct i2c_client *client, u8 reg, u8 val)
{
    int ret;
    u8 buf[2];
    buf[0] = reg;
    buf[1] = val;
    ret = i2c_master_send(client, buf, 2);
    if (ret != 2) {
		dev_err(&client->dev,
			"Failed to write reg 0x%04x=0x%02x, ret=%d\n",
			reg, val, ret);
		return ret < 0 ? ret : -EIO;
	}

	return 0;
}

static int pwm_write_array(struct i2c_client *client, u16 h)
{
    u8 reg = 0;
    for(reg=pwm_s; reg <= pwm_e; reg+=4){
        pwm_write_reg(client,reg, 0);
        pwm_write_reg(client,reg+1, 0);
        pwm_write_reg(client, reg + 2, (u8)(h & 0xff));
        pwm_write_reg(client, reg + 3, (u8)((h >> 8) & 0x0f));
    }
    return 0;
}
static int pwm_read_reg(struct i2c_client *client, u8 reg, u8 *val)
{
    struct i2c_msg zzj[2];
    u8 reg_buf;
    int ret;
    reg_buf = reg;
    zzj[0].addr = client->addr;
    zzj[0].flags = 0;
    zzj[0].len = 1;
    zzj[0].buf = &reg_buf;
    zzj[1].addr = client->addr;
    zzj[1].flags = 1;
    zzj[1].len = 1;
    zzj[1].buf = val;
    ret = i2c_transfer(client->adapter, zzj, 2);
    if (ret != 2) {
        dev_err(&client->dev, "i2c read error: %d\n", ret);
        return ret < 0 ? ret : -EIO;
    }
    return 0;
}
static int pwm_set_50hz(struct i2c_client *client)
{
    int ret;
    u8 old_mode;
    u8 sleep_mode;
    u8 wake_mode;
    u8 val;

    ret = pwm_read_reg(client, PCA9685_MODE1, &old_mode);
    if (ret)
        return ret;

    printk("old MODE1 = 0x%02x\n", old_mode);

    sleep_mode = (old_mode & ~PCA9685_RESTART) | PCA9685_SLEEP;

    ret = pwm_write_reg(client, PCA9685_MODE1, sleep_mode);
    if (ret)
        return ret;

    ret = pwm_write_reg(client, PCA9685_PRESCALE, 0x79);
    if (ret)
        return ret;

    wake_mode = old_mode & ~PCA9685_SLEEP;

    ret = pwm_write_reg(client, PCA9685_MODE1, wake_mode);
    if (ret)
        return ret;

    msleep(5);

    ret = pwm_write_reg(client, PCA9685_MODE1, wake_mode | PCA9685_RESTART);
    if (ret)
        return ret;

    ret = pwm_write_reg(client, PCA9685_MODE2, 0x04);
    if (ret)
        return ret;

    ret = pwm_read_reg(client, PCA9685_MODE1, &val);
    if (!ret)
        printk("new MODE1 = 0x%02x\n", val);

    ret = pwm_read_reg(client, PCA9685_PRESCALE, &val);
    if (!ret)
        printk("PRESCALE = 0x%02x\n", val);

    return 0;
}
static int xun_huan(struct i2c_client *client)
{
    u16 i=0;
    for(i=0; i<512; i+=8)
    {
        pwm_write_array(client, i);
        //msleep(2);
    }
    for(i=512; i>0; i-=8)
    {
        pwm_write_array(client, i);
        //msleep(2);
    }
    return 0;
}
static int pwm_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
    int ret;
    u8 val=0;
    struct pwm_text *pwm;

    printk("pwm probe\n");
    pwm = devm_kzalloc(&client->dev, sizeof(struct pwm_text), GFP_KERNEL);
    if (!pwm)
        return -ENOMEM;
    pwm->client = client;
    pwm->pd = devm_gpiod_get(&client->dev, "de", GPIOD_OUT_LOW);

    i2c_set_clientdata(client, pwm);
    ret=pwm_read_reg(client, 0x00, &val);
    printk("pwm probe val: %d\n", val);
    gpiod_set_value_cansleep(pwm->pd, 0);
    pwm_set_50hz(client);
    xun_huan(client);
    //printk("这里\n");
    return 0;
}

static int pwm_remove(struct i2c_client *client)
{
    return 0;
}
static const struct of_device_id pwm_of_match[] = {
    {.compatible = "nxp,pca9685-pwm"},
    {/*无*/}
};
static const struct i2c_device_id pwm_id_table[] = {
    {"nxp,pca9685-pwm", 0 },
    {/*无*/}
};
static struct i2c_driver pwm_driver = {
    .driver = {
        .name = "nxp,pca9685-pwm",
        .of_match_table = pwm_of_match,
    },
    .probe = pwm_probe,
    .remove = pwm_remove,
    .id_table = pwm_id_table,

};
module_i2c_driver(pwm_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("zzj");
MODULE_DESCRIPTION("RK3568 pwm driver");