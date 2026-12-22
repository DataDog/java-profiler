---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:08:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 22 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 17-25 cores)</summary>

```
1797941112 25
1797941117 25
1797941122 25
1797941127 25
1797941132 25
1797941137 25
1797941142 25
1797941147 25
1797941152 25
1797941157 25
1797941162 25
1797941167 25
1797941172 25
1797941177 25
1797941182 25
1797941187 25
1797941192 25
1797941197 25
1797941202 25
1797941207 25
```
</details>

---

