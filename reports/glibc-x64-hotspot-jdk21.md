---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-07 06:52:59 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 7 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (3 unique values: 13-32 cores)</summary>

```
1796644170 32
1796644175 32
1796644180 32
1796644185 32
1796644190 32
1796644195 32
1796644200 32
1796644205 32
1796644210 32
1796644215 15
1796644220 15
1796644225 13
1796644230 13
1796644235 13
1796644240 13
1796644245 13
1796644250 13
1796644255 13
1796644260 13
1796644265 13
```
</details>

---

