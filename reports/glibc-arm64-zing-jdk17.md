---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 12:15:38 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 170 |
| Sample Rate | 2.83/sec |
| Health Score | 177% |
| Threads | 8 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 6 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 32-64 cores)</summary>

```
1797873067 47
1797873072 47
1797873077 47
1797873082 47
1797873087 47
1797873092 47
1797873097 47
1797873102 47
1797873107 47
1797873112 47
1797873117 47
1797873122 47
1797873127 64
1797873132 64
1797873137 52
1797873142 52
1797873147 52
1797873152 52
1797873157 52
1797873162 52
```
</details>

---

