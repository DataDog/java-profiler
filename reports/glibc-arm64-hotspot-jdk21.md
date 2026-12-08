---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 10:22:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 24-64 cores)</summary>

```
1796743075 42
1796743080 42
1796743085 59
1796743090 59
1796743095 59
1796743100 64
1796743105 64
1796743110 36
1796743115 36
1796743120 36
1796743125 36
1796743130 36
1796743135 36
1796743140 24
1796743145 24
1796743150 24
1796743155 24
1796743160 24
1796743165 24
1796743170 24
```
</details>

---

