---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 13:57:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 948 |
| Sample Rate | 15.80/sec |
| Health Score | 988% |
| Threads | 13 |
| Allocations | 895 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1189 |
| Sample Rate | 19.82/sec |
| Health Score | 1239% |
| Threads | 16 |
| Allocations | 778 |

<details>
<summary>CPU Timeline (3 unique values: 51-54 cores)</summary>

```
1796756058 52
1796756063 52
1796756068 52
1796756073 52
1796756078 52
1796756083 52
1796756088 52
1796756093 52
1796756098 52
1796756103 52
1796756108 52
1796756113 54
1796756118 54
1796756123 54
1796756128 54
1796756133 54
1796756138 54
1796756143 54
1796756148 54
1796756153 54
```
</details>

---

