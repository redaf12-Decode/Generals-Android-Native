package com.generalsx.android;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

import java.util.List;

public final class VulkanProbeReportTest {
    private static final String SAMPLE = String.join("\n",
            "probe=1",
            "loaderApiVersion=1.3.275",
            "instanceExtensionCount=3",
            "hasSurfaceExtension=true",
            "hasAndroidSurfaceExtension=true",
            "surfaceRequested=true",
            "surface=created",
            "deviceCount=2",
            "status=ok",
            "device.0.name=Adreno (TM) 740",
            "device.0.type=integrated-gpu",
            "device.0.apiVersion=1.3.128",
            "device.0.driverVersion=0x8010a000",
            "device.0.queueFamilyCount=3",
            "device.0.graphicsQueue=true",
            "device.0.computeQueue=true",
            "device.0.transferQueue=true",
            "device.0.swapchain=true",
            "device.0.surfaceSupported=true",
            "device.0.surfaceFormatCount=4",
            "device.0.presentModeCount=3",
            "device.0.logicalDevice=created",
            "device.1.name=Mali-G715",
            "device.1.type=integrated-gpu",
            "device.1.apiVersion=1.3.128",
            "device.1.graphicsQueue=true",
            "device.1.swapchain=false",
            "device.1.surfaceSupported=false",
            "device.1.logicalDevice=created");

    @Test
    public void parsesTopLevelValuesAndDevicesInOrder() {
        VulkanProbeReport report = VulkanProbeReport.parse(SAMPLE);

        assertEquals("ok", report.status());
        assertTrue(report.ok());
        assertEquals("1.3.275", report.loaderApiVersion());
        assertEquals("created", report.surfaceState());
        assertEquals(2, report.deviceCount());

        List<VulkanDeviceInfo> devices = report.devices();
        assertEquals("Adreno (TM) 740", devices.get(0).name());
        assertEquals("Mali-G715", devices.get(1).name());
        assertEquals(0, devices.get(0).index());
        assertEquals(1, devices.get(1).index());
    }

    @Test
    public void parsesDeviceFlagsAndCounts() {
        VulkanProbeReport report = VulkanProbeReport.parse(SAMPLE);
        VulkanDeviceInfo adreno = report.devices().get(0);
        VulkanDeviceInfo mali = report.devices().get(1);

        assertTrue(adreno.graphicsQueue());
        assertTrue(adreno.computeQueue());
        assertTrue(adreno.transferQueue());
        assertTrue(adreno.swapchain());
        assertTrue(adreno.surfaceSupported());
        assertEquals(3, adreno.queueFamilyCount());
        assertEquals("4", adreno.surfaceFormatCount());
        assertEquals("created", adreno.logicalDevice());

        assertFalse(mali.swapchain());
        assertFalse(mali.surfaceSupported());
    }

    @Test
    public void malformedLinesAreIgnored() {
        VulkanProbeReport report = VulkanProbeReport.parse(
                "status=ok\nnot a key value\n=device-without-key\ndevice.x.name=bad\n"
                        + "device.0.name=Good\n");

        assertEquals("ok", report.status());
        assertEquals(1, report.deviceCount());
        assertEquals("Good", report.devices().get(0).name());
    }

    @Test
    public void declaredDeviceCountWinsWhenFieldsAreMissing() {
        VulkanProbeReport report = VulkanProbeReport.parse("status=ok\ndeviceCount=3\n");

        assertEquals(3, report.deviceCount());
        assertEquals("unknown", report.devices().get(2).name());
    }

    @Test
    public void errorFactoryProducesANonOkReport() {
        VulkanProbeReport report = VulkanProbeReport.error("library-unavailable", "UnsatisfiedLinkError");

        assertEquals("library-unavailable", report.status());
        assertFalse(report.ok());
        assertEquals("UnsatisfiedLinkError", report.detail());
        assertEquals(0, report.deviceCount());
    }

    @Test
    public void displayStringMentionsEveryDevice() {
        String text = VulkanProbeReport.parse(SAMPLE).toDisplayString();

        assertTrue(text.contains("status: ok"));
        assertTrue(text.contains("Adreno (TM) 740"));
        assertTrue(text.contains("Mali-G715"));
    }
}
