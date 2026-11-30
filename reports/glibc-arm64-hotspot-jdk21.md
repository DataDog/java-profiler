---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-11-30 09:23:42 EST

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
| CPU Cores (start) | 44 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 35-64 cores)</summary>

```
1796048180 44
1796048185 44
1796048190 64
1796048195 64
1796048200 64
1796048205 64
1796048210 64
1796048215 64
1796048220 64
1796048225 64
1796048230 64
1796048235 64
1796048240 64
1796048245 64
1796048250 64
1796048255 64
1796048260 64
1796048265 64
1796048270 64
1796048275 64
```
</details>

---

