---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 10:24:30 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 70 |
| Sample Rate | 1.17/sec |
| Health Score | 73% |
| Threads | 10 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 59-66 cores)</summary>

```
1797607171 59
1797607176 59
1797607181 59
1797607186 61
1797607191 61
1797607196 61
1797607201 61
1797607206 61
1797607211 61
1797607216 61
1797607221 61
1797607226 61
1797607231 61
1797607236 61
1797607241 61
1797607246 61
1797607251 61
1797607256 61
1797607261 61
1797607266 61
```
</details>

---

