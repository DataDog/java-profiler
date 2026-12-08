---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 12:19:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 8 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 30-32 cores)</summary>

```
1796750097 30
1796750102 30
1796750107 30
1796750112 30
1796750117 30
1796750122 30
1796750127 30
1796750132 30
1796750137 30
1796750142 30
1796750147 30
1796750152 30
1796750157 30
1796750162 30
1796750167 32
1796750172 32
1796750177 32
1796750182 32
1796750187 32
1796750192 32
```
</details>

---

