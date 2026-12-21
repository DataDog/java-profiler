---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-21 12:15:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 21 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 7 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 21-31 cores)</summary>

```
1797873027 31
1797873032 31
1797873037 31
1797873042 31
1797873047 31
1797873052 31
1797873057 31
1797873062 30
1797873067 30
1797873072 30
1797873077 30
1797873082 30
1797873087 30
1797873092 30
1797873097 30
1797873102 21
1797873107 21
1797873112 21
1797873117 21
1797873122 21
```
</details>

---

