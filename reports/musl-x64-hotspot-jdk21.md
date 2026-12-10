---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:44:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 12 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 12 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 39-74 cores)</summary>

```
1796928037 41
1796928042 41
1796928047 41
1796928052 41
1796928057 41
1796928062 41
1796928067 41
1796928072 41
1796928077 41
1796928082 41
1796928087 41
1796928092 41
1796928097 41
1796928102 41
1796928107 41
1796928112 41
1796928117 41
1796928122 74
1796928127 74
1796928132 74
```
</details>

---

