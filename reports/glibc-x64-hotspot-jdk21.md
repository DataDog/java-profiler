---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 06:24:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 8 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 57-66 cores)</summary>

```
1796124020 57
1796124025 57
1796124030 66
1796124035 66
1796124040 61
1796124045 61
1796124050 61
1796124055 61
1796124060 58
1796124065 58
1796124070 58
1796124075 58
1796124080 58
1796124085 58
1796124090 58
1796124095 58
1796124100 58
1796124105 58
1796124110 58
1796124115 58
```
</details>

---

